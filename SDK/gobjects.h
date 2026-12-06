#pragma once
#include "../Core/driver.h"
#include "../Core/globals.h"
#include <string>
#include <vector>
#include <functional>
#include <iostream>

//
// How the offset works:
//   The signature "48 8B 05 ? ? ? ? 8B 54 C8 08" resolves like:
//     Addr + 7 + *(int32*)(Addr+3) - 0x8  =>  GObjects address
//   We hardcode the final result directly as an offset from base.
//
// Steam offset : 0x8D98B40
// Xbox  offset : 0x884FD88
//
// TUObjectArray lives at:  BaseAddress + GObjects_Offset - 0x8
//   [+0x00]  int32  MaxElements
//   [+0x04]  int32  NumElements
//   [+0x08]  FUObjectItem*  Objects   <-- pointer to the flat array
//
// FUObjectItem (0x18 bytes each):
//   [+0x00]  UObject*  Object
//   [+0x08]  int32     Flags
//   [+0x0C]  int32     ClusterIndex
//   [+0x10]  int32     SerialNumber
//   [+0x14]  int32     Pad
//
// UObject layout (SoT):
//   [+0x00]  void*     VTable
//   [+0x08]  UClass*   ClassPrivate     (Class  = 0x08)
//   [+0x0C]  int32     InternalIndex    (Index  = 0x0C)
//   [+0x10]  ... padding / flags ...
//   [+0x24]  FName     NamePrivate      (Name   = 0x24)
//               FName: { int32 ComparisonIndex, int32 Number }
//   [+0x30]  UObject*  OuterPrivate     (Outer  = 0x30)
// ============================================================

namespace GObjectsOffsets
{
    // Final resolved offset (base + offset - 0x8 = TUObjectArray)
    inline constexpr uintptr_t Steam = 0x8D98B40;
    inline constexpr uintptr_t Xbox = 0x884FD88;

    // Set at runtime by GObjects::Initialize()
    inline uintptr_t Active = 0;
}

namespace UObjectOffsets
{
    inline constexpr uintptr_t VTable = 0x00;
    inline constexpr uintptr_t ClassPrivate = 0x08;
    inline constexpr uintptr_t InternalIndex = 0x0C;
    inline constexpr uintptr_t NamePrivate = 0x24;  // FName { int32, int32 }
    inline constexpr uintptr_t OuterPrivate = 0x30;
}

namespace FNameOffsets
{
    inline constexpr uintptr_t ComparisonIndex = 0x00; // int32 - index into GNames
    inline constexpr uintptr_t Number = 0x04; // int32 - disambiguation number
}

inline constexpr size_t FUOBJECTITEM_SIZE = 0x18;

// TUObjectArray   - mirrored header read from remote process
struct TUObjectArrayHeader
{
    int32_t  MaxElements;   // +0x00
    int32_t  NumElements;   // +0x04
    uintptr_t ObjectsPtr;   // +0x08  (pointer to FUObjectItem[])
};

// GObjects   - singleton accessor
class GObjects
{
public:

    static GObjects& Get()
    {
        static GObjects instance;
        return instance;
    }

    // Initialize
    //   Call once after DetectGameVersion() sets GameVersion.
    //   Reads the TUObjectArray header from the remote process.
    bool Initialize()
    {
        uintptr_t base = driver::get_base_address();
        if (!base)
        {
            std::cerr << "[GObjects] Error: base address not available\n";
            return false;
        }

        // Use the offset found by pattern scanning
        // GObjectsOffsets::Active is set by SDK::UpdateOffsetsFromSignatures()
        if (!GObjectsOffsets::Active)
        {
            std::cerr << "[GObjects] Error: GObjectsOffsets::Active not set. Call UpdateOffsetsFromSignatures() first.\n";
            return false;
        }

        // Address of the TUObjectArrayHeader in the remote process
        // = base + offset (offset already includes the -0x8 adjustment from pattern scanning)
        m_HeaderAddr = base + GObjectsOffsets::Active;

        if (!Refresh())
        {
            std::cerr << "[GObjects] Error: failed to read TUObjectArray header\n";
            return false;
        }

        std::cout << "[GObjects] Initialized OK\n";
        std::cout << "  HeaderAddr : 0x" << std::hex << m_HeaderAddr << "\n";
        std::cout << "  ObjectsPtr : 0x" << m_Header.ObjectsPtr << "\n";
        std::cout << "  NumElements: " << std::dec << m_Header.NumElements << "\n";
        std::cout << "  MaxElements: " << m_Header.MaxElements << "\n";

        m_Initialized = true;
        return true;
    }

    // Refresh   - re-reads the header (cheap, call each frame if needed)
    bool Refresh()
    {
        TUObjectArrayHeader hdr{};

        // Read MaxElements (int32) + NumElements (int32)
        if (!driver::read_memory(m_HeaderAddr, &hdr.MaxElements, sizeof(int32_t)))
            return false;
        if (!driver::read_memory(m_HeaderAddr + 0x4, &hdr.NumElements, sizeof(int32_t)))
            return false;

        // Read the Objects pointer (uintptr_t)
        if (!driver::read_memory(m_HeaderAddr + 0x8, &hdr.ObjectsPtr, sizeof(uintptr_t)))
            return false;

        if (!hdr.ObjectsPtr || hdr.NumElements <= 0 || hdr.NumElements > 600000)
            return false;

        m_Header = hdr;
        return true;
    }

    // GetObjectPtr   - returns remote UObject* at index i
    // Returns 0 on failure or null entry.
    uintptr_t GetObjectPtr(int32_t index) const
    {
        if (!m_Initialized || index < 0 || index >= m_Header.NumElements)
            return 0;

        uintptr_t itemAddr = m_Header.ObjectsPtr + (static_cast<uintptr_t>(index) * FUOBJECTITEM_SIZE);

        uintptr_t objPtr = 0;
        if (!driver::read_memory(itemAddr, &objPtr, sizeof(uintptr_t)))
            return 0;

        return objPtr;
    }

    // GetInternalIndex   - reads UObject::InternalIndex
    int32_t GetInternalIndex(uintptr_t objPtr) const
    {
        if (!is_valid(objPtr)) return -1;
        int32_t idx = -1;
        driver::read_memory(objPtr + UObjectOffsets::InternalIndex, &idx, sizeof(int32_t));
        return idx;
    }

    // GetClassPtr   - reads UObject::ClassPrivate
    uintptr_t GetClassPtr(uintptr_t objPtr) const
    {
        if (!is_valid(objPtr)) return 0;
        uintptr_t cls = 0;
        driver::read_memory(objPtr + UObjectOffsets::ClassPrivate, &cls, sizeof(uintptr_t));
        return cls;
    }

    // GetOuterPtr   - reads UObject::OuterPrivate
    uintptr_t GetOuterPtr(uintptr_t objPtr) const
    {
        if (!is_valid(objPtr)) return 0;
        uintptr_t outer = 0;
        driver::read_memory(objPtr + UObjectOffsets::OuterPrivate, &outer, sizeof(uintptr_t));
        return outer;
    }

    // GetNameIndex   - reads FName::ComparisonIndex from a UObject
    int32_t GetNameIndex(uintptr_t objPtr) const
    {
        if (!is_valid(objPtr)) return -1;
        int32_t nameIdx = -1;
        driver::read_memory(objPtr + UObjectOffsets::NamePrivate + FNameOffsets::ComparisonIndex,
            &nameIdx, sizeof(int32_t));
        return nameIdx;
    }

    // GetNameNumber   - reads FName::Number from a UObject
    int32_t GetNameNumber(uintptr_t objPtr) const
    {
        if (!is_valid(objPtr)) return 0;
        int32_t num = 0;
        driver::read_memory(objPtr + UObjectOffsets::NamePrivate + FNameOffsets::Number,
            &num, sizeof(int32_t));
        return num;
    }

    // GetObjectName
    //   Resolves the FName to a string using the existing GNames
    //   system already in the SDK (SDK::ReadName / the GNames offset).
    //   We expose a callback-based resolver so GObjects doesn't need
    //   to duplicate the name-reading logic.
    //
    //   Usage:
    //     GObjects::Get().SetNameResolver([](int32_t idx) -> std::string {
    //         return g_SDK->ReadNameByIndex(idx);   // your existing impl
    //     });
    using NameResolver = std::function<std::string(int32_t nameIndex)>;

    void SetNameResolver(NameResolver resolver)
    {
        m_NameResolver = std::move(resolver);
    }

    std::string GetObjectName(uintptr_t objPtr) const
    {
        int32_t idx = GetNameIndex(objPtr);
        if (idx < 0 || !m_NameResolver)
            return "";

        std::string name = m_NameResolver(idx);

        int32_t number = GetNameNumber(objPtr);
        if (number > 0)
            name += "_" + std::to_string(number - 1);

        return name;
    }

    // GetFullName
    //   Returns "ClassName OuterName.ObjectName"
    //   (mimics UObject::GetFullName)
    std::string GetFullName(uintptr_t objPtr) const
    {
        if (!m_Initialized || !is_valid(objPtr))
            return "";

        std::string name = GetObjectName(objPtr);
        if (name.empty()) return "";

        // Walk the Outer chain
        std::string fullName = name;
        uintptr_t outer = GetOuterPtr(objPtr);
        while (is_valid(outer))
        {
            std::string outerName = GetObjectName(outer);
            if (outerName.empty()) break;
            fullName = outerName + "." + fullName;
            outer = GetOuterPtr(outer);
        }

        // Prepend class name
        uintptr_t cls = GetClassPtr(objPtr);
        if (is_valid(cls))
        {
            std::string clsName = GetObjectName(cls);
            if (!clsName.empty())
                fullName = clsName + " " + fullName;
        }

        return fullName;
    }

    //FindObject
    //   Linear scan for the first object whose full name matches.
    //   Use sparingly (O(n) scan over up to 600k objects).
    //   Returns 0 if not found.
    //
    //   Example:
    //     uintptr_t obj = GObjects::Get().FindObject(
    //         "BP_PlayerController_C /Game/...");
    uintptr_t FindObject(const std::string& fullName) const
    {
        if (!m_Initialized) return 0;

        for (int32_t i = 0; i < m_Header.NumElements; ++i)
        {
            uintptr_t objPtr = GetObjectPtr(i);
            if (!is_valid(objPtr)) continue;

            if (GetFullName(objPtr) == fullName)
                return objPtr;
        }
        return 0;
    }

    // FindObjectByName
    //   Faster search — only compares the short object name,
    //   not the full outer chain.  Good for finding CDOs or
    //   well-known singletons.
    uintptr_t FindObjectByName(const std::string& name) const
    {
        if (!m_Initialized) return 0;

        for (int32_t i = 0; i < m_Header.NumElements; ++i)
        {
            uintptr_t objPtr = GetObjectPtr(i);
            if (!is_valid(objPtr)) continue;

            if (GetObjectName(objPtr) == name)
                return objPtr;
        }
        return 0;
    }

    // ForEach
    //   Iterate over all valid objects and invoke a callback.
    //   Callback signature:  void(uintptr_t objPtr, int32_t index)
    //   Return false from callback to stop iteration early.
    void ForEach(std::function<bool(uintptr_t objPtr, int32_t index)> callback) const
    {
        if (!m_Initialized) return;

        for (int32_t i = 0; i < m_Header.NumElements; ++i)
        {
            uintptr_t objPtr = GetObjectPtr(i);
            if (!is_valid(objPtr)) continue;

            if (!callback(objPtr, i))
                break;
        }
    }

    // FindAllByClassName
    //   Returns all UObject pointers whose class name matches.
    //
    //   Example:
    //     auto players = GObjects::Get().FindAllByClassName("BP_PlayerCharacter_C");
    std::vector<uintptr_t> FindAllByClassName(const std::string& className) const
    {
        std::vector<uintptr_t> results;
        if (!m_Initialized) return results;

        for (int32_t i = 0; i < m_Header.NumElements; ++i)
        {
            uintptr_t objPtr = GetObjectPtr(i);
            if (!is_valid(objPtr)) continue;

            uintptr_t cls = GetClassPtr(objPtr);
            if (!is_valid(cls)) continue;

            if (GetObjectName(cls) == className)
                results.push_back(objPtr);
        }
        return results;
    }

    // Accessors
    bool IsInitialized()  const { return m_Initialized; }
    int32_t NumElements() const { return m_Header.NumElements; }
    int32_t MaxElements() const { return m_Header.MaxElements; }
    uintptr_t ObjectsPtr() const { return m_Header.ObjectsPtr; }
    uintptr_t HeaderAddr() const { return m_HeaderAddr; }

private:
    GObjects() = default;

    bool                m_Initialized = false;
    uintptr_t           m_HeaderAddr = 0;
    TUObjectArrayHeader m_Header = {};
    NameResolver        m_NameResolver;
};

inline GObjects& g_GObjects = GObjects::Get();