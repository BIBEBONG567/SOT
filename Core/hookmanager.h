#pragma once
#include "driver.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <iostream>
#include <cstring>

// HOOK MANAGER - Inline Hooking via Driver
// Soporta hooks x64 con trampoline

struct HookEntry
{
    std::string     Name;
    uintptr_t       TargetAddress;      // Dirección de la función a hookear
    uintptr_t       ShellcodeAddress;    // Memoria allocada para shellcode
    uintptr_t       TrampolineAddress;   // Memoria allocada para trampoline
    std::vector<uint8_t> OriginalBytes;  // Bytes originales (para unhook)
    size_t          HookSize;            // Cuántos bytes pisamos (mínimo 14 para x64 abs JMP)
    bool            Active;
};

class HookManager
{
public:
    static constexpr size_t MIN_HOOK_SIZE_X64 = 14;    // MOV RAX, addr (10) + JMP RAX (2) + NOP padding
    static constexpr size_t SHELLCODE_ALLOC_SIZE = 4096;
    static constexpr size_t TRAMPOLINE_ALLOC_SIZE = 256;

    static HookManager& Instance()
    {
        static HookManager instance;
        return instance;
    }

    uintptr_t FindFunction(const char* signature, const char* name = "")
    {
        uintptr_t base = driver::get_base_address();
        if (!base)
        {
            std::cerr << "[HookManager] Error: Base address no disponible" << std::endl;
            return 0;
        }

        uintptr_t result = driver::scan_signature(base, signature);
        if (result)
        {
            std::cout << "[HookManager] " << name << " encontrada en 0x"
                << std::hex << result << std::dec << std::endl;
        }
        else
        {
            std::cerr << "[HookManager] " << name << " NO encontrada" << std::endl;
        }

        return result;
    }

    // INSTALAR INLINE HOOK (x64 Absolute JMP)
    // hookSize: cuántos bytes de instrucciones pisamos (mínimo 14, debe estar alineado a instrucciones completas)
    // shellcode: bytes del shellcode a ejecutar
    // shellcodeSize: tamaño del shellcode
    // returnToOriginal: si true, el shellcode debe terminar con un JMP al trampoline (se agrega automáticamente)
    bool InstallHook(
        const std::string& name,
        uintptr_t targetAddress,
        const uint8_t* shellcode,
        size_t shellcodeSize,
        size_t hookSize = MIN_HOOK_SIZE_X64,
        bool returnToOriginal = true)
    {
        if (!targetAddress || targetAddress < 0x10000)
        {
            std::cerr << "[HookManager] Dirección inválida para hook: " << name << std::endl;
            return false;
        }

        if (hookSize < MIN_HOOK_SIZE_X64)
        {
            std::cerr << "[HookManager] hookSize debe ser >= " << MIN_HOOK_SIZE_X64
                << " para x64 absolute JMP" << std::endl;
            return false;
        }

        // Verificar que no esté ya hookeado
        if (m_Hooks.find(name) != m_Hooks.end() && m_Hooks[name].Active)
        {
            std::cout << "[HookManager] Hook '" << name << "' ya está activo" << std::endl;
            return true;
        }

        HookEntry entry{};
        entry.Name = name;
        entry.TargetAddress = targetAddress;
        entry.HookSize = hookSize;
        entry.Active = false;

        // PASO 1: Leer bytes originales
        entry.OriginalBytes.resize(hookSize);
        if (!driver::read_memory(targetAddress, entry.OriginalBytes.data(), hookSize))
        {
            std::cerr << "[HookManager] Error leyendo bytes originales" << std::endl;
            return false;
        }

        //PASO 2: Allocar memoria para TRAMPOLINE
        // Trampoline = bytes originales + JMP de vuelta a (target + hookSize)
        entry.TrampolineAddress = driver::allocate_virtual(
            TRAMPOLINE_ALLOC_SIZE,
            PAGE_EXECUTE_READWRITE
        );

        if (!entry.TrampolineAddress)
        {
            std::cerr << "[HookManager] Error allocando trampoline" << std::endl;
            return false;
        }

        // Construir trampoline: [bytes originales] + [JMP ABS a target+hookSize]
        std::vector<uint8_t> trampolineBytes;
        // Copiar instrucciones originales
        trampolineBytes.insert(trampolineBytes.end(),
            entry.OriginalBytes.begin(), entry.OriginalBytes.end());

        // Agregar JMP absoluto de vuelta: MOV RAX, addr; JMP RAX
        uintptr_t returnAddress = targetAddress + hookSize;
        AppendAbsoluteJmp(trampolineBytes, returnAddress);

        // Escribir trampoline en memoria remota
        if (!driver::write_memory(entry.TrampolineAddress,
            trampolineBytes.data(), trampolineBytes.size()))
        {
            std::cerr << "[HookManager] Error escribiendo trampoline" << std::endl;
            driver::free_virtual(entry.TrampolineAddress);
            return false;
        }

        // PASO 3: Allocar memoria para SHELLCODE
        entry.ShellcodeAddress = driver::allocate_virtual(
            SHELLCODE_ALLOC_SIZE,
            PAGE_EXECUTE_READWRITE
        );

        if (!entry.ShellcodeAddress)
        {
            std::cerr << "[HookManager] Error allocando shellcode" << std::endl;
            driver::free_virtual(entry.TrampolineAddress);
            return false;
        }

        // Construir shellcode completo
        std::vector<uint8_t> fullShellcode;
        fullShellcode.insert(fullShellcode.end(), shellcode, shellcode + shellcodeSize);

        // Si debe retornar a la ejecución original, agregar JMP al trampoline
        if (returnToOriginal)
        {
            AppendAbsoluteJmp(fullShellcode, entry.TrampolineAddress);
        }

        // Escribir shellcode en memoria remota
        if (!driver::write_memory(entry.ShellcodeAddress,
            fullShellcode.data(), fullShellcode.size()))
        {
            std::cerr << "[HookManager] Error escribiendo shellcode" << std::endl;
            driver::free_virtual(entry.TrampolineAddress);
            driver::free_virtual(entry.ShellcodeAddress);
            return false;
        }

        // PASO 4: Parchear la función original
        // Construir el JMP: MOV RAX, shellcodeAddr; JMP RAX; + NOPs
        std::vector<uint8_t> hookBytes;
        AppendAbsoluteJmp(hookBytes, entry.ShellcodeAddress);

        // Rellenar con NOPs si hookSize > 14
        while (hookBytes.size() < hookSize)
            hookBytes.push_back(0x90); // NOP

        // Cambiar protecciones si es necesario
        DWORD oldProtect = driver::protect_virtual(targetAddress, hookSize, PAGE_EXECUTE_READWRITE);

        // Escribir el hook
        if (!driver::write_memory(targetAddress, hookBytes.data(), hookBytes.size()))
        {
            std::cerr << "[HookManager] Error escribiendo hook" << std::endl;
            driver::free_virtual(entry.TrampolineAddress);
            driver::free_virtual(entry.ShellcodeAddress);
            return false;
        }

        // Restaurar protecciones
        if (oldProtect)
            driver::protect_virtual(targetAddress, hookSize, oldProtect);

        entry.Active = true;
        m_Hooks[name] = entry;

        std::cout << "[HookManager] Hook '" << name << "' instalado exitosamente" << std::endl;
        std::cout << "  Target:     0x" << std::hex << targetAddress << std::endl;
        std::cout << "  Shellcode:  0x" << entry.ShellcodeAddress << std::endl;
        std::cout << "  Trampoline: 0x" << entry.TrampolineAddress << std::dec << std::endl;

        return true;
    }

    // INSTALAR HOOK CON SHARED MEMORY (para comunicación bidireccional)
    // Alloca una zona de datos en el proceso remoto donde el shellcode
    // puede escribir valores que luego lees con read_memory.
    struct SharedHookData
    {
        uintptr_t DataAddress;      // Dirección de la zona de datos compartida
        size_t    DataSize;
    };

    bool InstallHookWithSharedData(
        const std::string& name,
        uintptr_t targetAddress,
        const uint8_t* shellcode,
        size_t shellcodeSize,
        size_t hookSize,
        size_t sharedDataSize,
        SharedHookData& outSharedData)
    {
        // Allocar zona de datos compartida (RW, no necesita execute)
        uintptr_t dataAddr = driver::allocate_virtual(
            sharedDataSize,
            PAGE_READWRITE
        );

        if (!dataAddr)
        {
            std::cerr << "[HookManager] Error allocando shared data" << std::endl;
            return false;
        }

        // Inicializar a cero
        std::vector<uint8_t> zeros(sharedDataSize, 0);
        driver::write_memory(dataAddr, zeros.data(), sharedDataSize);

        outSharedData.DataAddress = dataAddr;
        outSharedData.DataSize = sharedDataSize;

        // Instalar el hook normal
        if (!InstallHook(name, targetAddress, shellcode, shellcodeSize, hookSize, true))
        {
            driver::free_virtual(dataAddr);
            return false;
        }

        // Guardar referencia a shared data
        m_SharedData[name] = outSharedData;

        return true;
    }

    // DESINSTALAR HOOK (restaurar bytes originales)
    bool RemoveHook(const std::string& name)
    {
        auto it = m_Hooks.find(name);
        if (it == m_Hooks.end())
        {
            std::cerr << "[HookManager] Hook '" << name << "' no encontrado" << std::endl;
            return false;
        }

        HookEntry& entry = it->second;

        if (!entry.Active)
            return true;

        // Restaurar bytes originales
        DWORD oldProtect = driver::protect_virtual(
            entry.TargetAddress, entry.HookSize, PAGE_EXECUTE_READWRITE
        );

        driver::write_memory(
            entry.TargetAddress,
            entry.OriginalBytes.data(),
            entry.OriginalBytes.size()
        );

        if (oldProtect)
            driver::protect_virtual(entry.TargetAddress, entry.HookSize, oldProtect);

        // Liberar memoria allocada
        if (entry.ShellcodeAddress)
            driver::free_virtual(entry.ShellcodeAddress);

        if (entry.TrampolineAddress)
            driver::free_virtual(entry.TrampolineAddress);

        // Liberar shared data si existe
        auto sharedIt = m_SharedData.find(name);
        if (sharedIt != m_SharedData.end())
        {
            driver::free_virtual(sharedIt->second.DataAddress);
            m_SharedData.erase(sharedIt);
        }

        entry.Active = false;
        std::cout << "[HookManager] Hook '" << name << "' removido" << std::endl;

        return true;
    }

    // DESINSTALAR TODOS LOS HOOKS
    void RemoveAllHooks()
    {
        for (auto& pair : m_Hooks)
        {
            if (pair.second.Active)
                RemoveHook(pair.first);
        }
        m_Hooks.clear();
        m_SharedData.clear();
    }

    // UTILIDADES

    // Leer datos de la shared memory de un hook
    template<typename T>
    T ReadSharedData(const std::string& hookName, size_t offset = 0)
    {
        auto it = m_SharedData.find(hookName);
        if (it == m_SharedData.end())
            return T{};

        T value{};
        driver::read_memory(it->second.DataAddress + offset, &value, sizeof(T));
        return value;
    }

    // Escribir datos en la shared memory de un hook
    template<typename T>
    bool WriteSharedData(const std::string& hookName, const T& value, size_t offset = 0)
    {
        auto it = m_SharedData.find(hookName);
        if (it == m_SharedData.end())
            return false;

        return driver::write_memory(it->second.DataAddress + offset, (void*)&value, sizeof(T));
    }

    // Obtener dirección del trampoline (función original)
    uintptr_t GetTrampoline(const std::string& name)
    {
        auto it = m_Hooks.find(name);
        if (it == m_Hooks.end())
            return 0;
        return it->second.TrampolineAddress;
    }

    bool IsHookActive(const std::string& name)
    {
        auto it = m_Hooks.find(name);
        if (it == m_Hooks.end())
            return false;
        return it->second.Active;
    }

    ~HookManager()
    {
        RemoveAllHooks();
    }

private:
    HookManager() = default;

    // JMP ABSOLUTO x64: MOV RAX, imm64; JMP RAX
    void AppendAbsoluteJmp(std::vector<uint8_t>& buffer, uintptr_t address)
    {
        // MOV RAX, imm64 (REX.W + B8+rd)
        buffer.push_back(0x48);  // REX.W
        buffer.push_back(0xB8);  // MOV RAX, imm64

        // 8 bytes de dirección (little-endian)
        for (int i = 0; i < 8; i++)
            buffer.push_back(static_cast<uint8_t>((address >> (i * 8)) & 0xFF));

        // JMP RAX
        buffer.push_back(0xFF);  // JMP
        buffer.push_back(0xE0);  // /4 = RAX

        // Total: 12 bytes (no 14, pero alineamos a 14 con NOPs en el caller)
    }

    std::unordered_map<std::string, HookEntry>      m_Hooks;
    std::unordered_map<std::string, SharedHookData>  m_SharedData;
};