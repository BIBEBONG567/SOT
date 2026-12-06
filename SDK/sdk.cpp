#include "SDK.h"
#include "../Core/Config.h"
#include "../Core/globals.h"
#include "gobjects.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include <Windows.h>


void SDK::CheckWorldChange()
{
    if (m_LastGWorld != Cache::GWorld)
    {
        m_LastGWorld = Cache::GWorld;
        m_CachedLightingController = 0;
        m_LightingControllers.clear();
        m_OriginalFogValues.clear();
        m_OriginalUnderwaterFogValues.clear();
        m_OriginalAlwaysDayValues.clear();
        m_WasNoFogActive = false;
        m_WasAlwaysDayActive = false;
        m_CachedOwnShip = 0; // ← resetear barco propio al cambiar de partida/mundo
    }
}

extern std::mutex g_ShipListMutex;
extern std::mutex g_PlayerListMutex;
extern std::mutex g_ItemListMutex;
extern std::mutex g_HostileListMutex;


// GAME VERSION DETECTION
bool SDK::DetectGameVersion()
{
    uintptr_t baseAddr = GetBaseAddress();
    if (!baseAddr)
    {
        std::cerr << "[!] Cannot detect version: base address is 0" << std::endl;
        return false;
    }

    std::cout << "[+] Detecting game version..." << std::endl;
    std::cout << "[+] Base Address: 0x" << std::hex << baseAddr << std::dec << std::endl;

    uintptr_t steamGWorld = data->intel_read<uintptr_t>(baseAddr + Offsets::Steam::GWorld);
    uintptr_t steamGNames = data->intel_read<uintptr_t>(baseAddr + Offsets::Steam::GNames);

    bool steamValid = false;
    if (steamGWorld > 0x10000 && steamGWorld < 0x7FFFFFFFFFFF &&
        steamGNames > 0x10000 && steamGNames < 0x7FFFFFFFFFFF)
    {
        uintptr_t gameInstance = data->intel_read<uintptr_t>(steamGWorld + Offsets::OwningGameInstance);
        if (gameInstance > 0x10000 && gameInstance < 0x7FFFFFFFFFFF)
        {
            uintptr_t localPlayers = data->intel_read<uintptr_t>(gameInstance + Offsets::LocalPlayerArray);
            if (localPlayers > 0x10000 && localPlayers < 0x7FFFFFFFFFFF)
            {
                steamValid = true;
            }
        }
    }

    uintptr_t xboxGWorld = data->intel_read<uintptr_t>(baseAddr + Offsets::Xbox::GWorld);
    uintptr_t xboxGNames = data->intel_read<uintptr_t>(baseAddr + Offsets::Xbox::GNames);

    bool xboxValid = false;
    if (xboxGWorld > 0x10000 && xboxGWorld < 0x7FFFFFFFFFFF &&
        xboxGNames > 0x10000 && xboxGNames < 0x7FFFFFFFFFFF)
    {
        uintptr_t gameInstance = data->intel_read<uintptr_t>(xboxGWorld + Offsets::OwningGameInstance);
        if (gameInstance > 0x10000 && gameInstance < 0x7FFFFFFFFFFF)
        {
            uintptr_t localPlayers = data->intel_read<uintptr_t>(gameInstance + Offsets::LocalPlayerArray);
            if (localPlayers > 0x10000 && localPlayers < 0x7FFFFFFFFFFF)
            {
                xboxValid = true;
            }
        }
    }

    if (steamValid && !xboxValid)
    {
        GameVersion::DetectedVersion = EGameVersion::Steam;
        Offsets::GWorld = Offsets::Steam::GWorld;
        Offsets::GNames = Offsets::Steam::GNames;

        std::cout << "[+] Detected version: STEAM" << std::endl;
        std::cout << "[+]   GWorld offset: 0x" << std::hex << Offsets::GWorld << std::dec << std::endl;
        std::cout << "[+]   GNames offset: 0x" << std::hex << Offsets::GNames << std::dec << std::endl;
        return true;
    }
    else if (xboxValid && !steamValid)
    {
        GameVersion::DetectedVersion = EGameVersion::Xbox;
        Offsets::GWorld = Offsets::Xbox::GWorld;
        Offsets::GNames = Offsets::Xbox::GNames;

        std::cout << "[+] Detected version: XBOX" << std::endl;
        std::cout << "[+]   GWorld offset: 0x" << std::hex << Offsets::GWorld << std::dec << std::endl;
        std::cout << "[+]   GNames offset: 0x" << std::hex << Offsets::GNames << std::dec << std::endl;
        return true;
    }
    else if (steamValid && xboxValid)
    {
        std::cout << "[!] Warning: Both Steam and Xbox offsets appear valid" << std::endl;
        std::cout << "[!] Defaulting to Steam offsets" << std::endl;

        GameVersion::DetectedVersion = EGameVersion::Steam;
        Offsets::GWorld = Offsets::Steam::GWorld;
        Offsets::GNames = Offsets::Steam::GNames;
        return true;
    }
    else
    {
        std::cerr << "[!] Error: Could not detect game version!" << std::endl;
        std::cerr << "[!] Steam GWorld read: 0x" << std::hex << steamGWorld << std::dec << std::endl;
        std::cerr << "[!] Xbox  GWorld read: 0x" << std::hex << xboxGWorld << std::dec << std::endl;
        return false;
    }
}

bool OutSDK::UPatternScan::DataCompare(BYTE* data, BYTE* sign, char* mask)
{
    for (; *mask; mask++, sign++, data++)
    {
        if (*mask == 'x' && *data != *sign)
        {
            return false;
        }
    }
    return true;
}

bool SDK::UpdateOffsetsFromSignatures()
{
    uintptr_t baseAddr = driver::get_base_address();
    if (!baseAddr)
    {
        std::cerr << "[UpdateOffsets] Failed: base address is 0" << std::endl;
        return false;
    }

    IMAGE_DOS_HEADER dosHeader{};
    if (!driver::read_memory(baseAddr, &dosHeader, sizeof(IMAGE_DOS_HEADER)) || dosHeader.e_magic != IMAGE_DOS_SIGNATURE) {
        std::cerr << "[UpdateOffsets] Failed to read DOS Header" << std::endl;
        return false;
    }

    IMAGE_NT_HEADERS ntHeaders{};
    if (!driver::read_memory(baseAddr + dosHeader.e_lfanew, &ntHeaders, sizeof(IMAGE_NT_HEADERS)) || ntHeaders.Signature != IMAGE_NT_SIGNATURE) {
        std::cerr << "[UpdateOffsets] Failed to read NT Headers" << std::endl;
        return false;
    }

    DWORD imageSize = ntHeaders.OptionalHeader.SizeOfImage;
    if (imageSize == 0 || imageSize > 0x20000000) {
        std::cerr << "[UpdateOffsets] Invalid ImageSize: 0x" << std::hex << imageSize << std::dec << std::endl;
        return false;
    }

    std::cout << "[UpdateOffsets] Reading 0x" << std::hex << imageSize << std::dec << " bytes of game memory..." << std::endl;
    
    // Allocate buffer for full image dump
    std::vector<BYTE> dump(imageSize);
    
    // Read in 1MB chunks to avoid driver buffer limits
    size_t chunkSize = 1024 * 1024; // 1MB
    for (size_t offset = 0; offset < imageSize; offset += chunkSize) {
        size_t remaining = imageSize - offset;
        size_t toRead = (chunkSize < remaining) ? chunkSize : remaining;
        
        if (!driver::read_memory(baseAddr + offset, dump.data() + offset, toRead)) {
            std::cerr << "[UpdateOffsets] Failed to read memory at offset 0x" << std::hex << offset << std::dec << std::endl;
            return false;
        }
    }

    // Lambda to find pattern in dumped memory
    auto FindPattern = [&](const char* sig, const char* mask) -> uintptr_t {
        size_t sigLen = strlen(mask);
        for (size_t i = 0; i < imageSize - sigLen; i++) {
            bool match = true;
            for (size_t j = 0; j < sigLen; j++) {
                if (mask[j] == 'x' && dump[i + j] != (BYTE)sig[j]) {
                    match = false;
                    break;
                }
            }
            if (match) return i; // Return offset from base, not absolute address
        }
        return 0;
    };

    // Lambda to resolve RIP-relative address (x64)
    // Instruction format: 48 8B 05 [RVA32]  (mov rax, [rip + rva])
    // Final address = instruction_addr + instruction_size + rva
    auto resolve_rip = [&](uintptr_t patternOffset, int instSize, int rvaOffset) -> uintptr_t {
        if (!patternOffset) return 0;
        
        // Read the RVA from the dumped buffer (not from driver, we already have the data)
        int32_t rva = *reinterpret_cast<int32_t*>(&dump[patternOffset + rvaOffset]);
        
        // Calculate absolute address: base + patternOffset + instSize + rva
        // Then convert back to offset from base: (base + patternOffset + instSize + rva) - base
        return patternOffset + instSize + rva;
    };

    // GWorld: 48 8B 05 ? ? ? ? 48 8B 88 ? ? ? ? 48 85 C9 74 06 48 8B 49 70
    // mov rax, [rip+?] ; mov rcx, [rax+?] ; test rcx, rcx ; jz +6 ; mov rcx, [rcx+70]
    uintptr_t addrWorld = FindPattern("\x48\x8B\x05\x00\x00\x00\x00\x48\x8B\x88\x00\x00\x00\x00\x48\x85\xC9\x74\x06\x48\x8B\x49\x70", "xxx????xxx????xxxxxxxxx");
    if (addrWorld) {
        Offsets::GWorld = resolve_rip(addrWorld, 7, 3);
        std::cout << "[UpdateOffsets] GWorld found at offset: 0x" << std::hex << Offsets::GWorld << std::dec << std::endl;
    } else {
        std::cerr << "[UpdateOffsets] GWorld pattern not found!" << std::endl;
    }

    // GNames: 48 89 1D ? ? ? ? 48 8B 5C 24 20 48 83 C4 28
    // mov [rip+?], rbx ; mov rbx, [rsp+20] ; add rsp, 28
    uintptr_t addrNames = FindPattern("\x48\x89\x1D\x00\x00\x00\x00\x48\x8B\x5C\x24\x20\x48\x83\xC4\x28", "xxx????xxxxxxxxx");
    if (addrNames) {
        Offsets::GNames = resolve_rip(addrNames, 7, 3);
        std::cout << "[UpdateOffsets] GNames found at offset: 0x" << std::hex << Offsets::GNames << std::dec << std::endl;
    } else {
        std::cerr << "[UpdateOffsets] GNames pattern not found!" << std::endl;
    }

    // Validate that we found both
    if (!Offsets::GWorld || !Offsets::GNames) {
        std::cerr << "[UpdateOffsets] Failed to find one or both offsets!" << std::endl;
        std::cerr << "  GWorld: 0x" << std::hex << Offsets::GWorld << std::dec << std::endl;
        std::cerr << "  GNames: 0x" << std::hex << Offsets::GNames << std::dec << std::endl;
        return false;
    }

    // Sanity check: offsets should be within image size
    if (Offsets::GWorld >= imageSize || Offsets::GNames >= imageSize) {
        std::cerr << "[UpdateOffsets] Invalid offsets detected (outside image bounds)!" << std::endl;
        return false;
    }

    std::cout << "[UpdateOffsets] Successfully updated offsets from signatures!" << std::endl;
    return true;
}

bool SDK::Initialize()
{
    std::cout << "[+] Inicializando SDK..." << std::endl;

    Cache::GWorld = data->intel_read<uintptr_t>(GetBaseAddress() + Offsets::GWorld);
    if (!Cache::GWorld)
    {
        std::cout << "[!] Error: No se pudo leer GWorld" << std::endl;
        return false;
    }
    std::cout << "[+] GWorld:  0x" << std::hex << Cache::GWorld << std::dec << std::endl;

    Cache::GNames = data->intel_read<uintptr_t>(GetBaseAddress() + Offsets::GNames);
    if (!Cache::GNames)
    {
        std::cout << "[!] Error:  No se pudo leer GNames" << std::endl;
        return false;
    }
    std::cout << "[+] GNames: 0x" << std::hex << Cache::GNames << std::dec << std::endl;

    uintptr_t gameInstance = data->intel_read<uintptr_t>(Cache::GWorld + Offsets::OwningGameInstance);
    uintptr_t localPlayers = data->intel_read<uintptr_t>(gameInstance + Offsets::LocalPlayerArray);
    Cache::LocalPlayer = data->intel_read<uintptr_t>(localPlayers);

    if (!Cache::LocalPlayer)
    {
        std::cout << "[!] Error:  No se pudo leer LocalPlayer" << std::endl;
        return false;
    }

    Cache::PlayerController = data->intel_read<uintptr_t>(Cache::LocalPlayer + Offsets::PlayerController);

    Cache::AcknowledgedPawn = data->intel_read<uintptr_t>(Cache::PlayerController + Offsets::AcknowledgedPawn);
    if (Cache::AcknowledgedPawn)
    {
        Cache::RootComponent = data->intel_read<uintptr_t>(Cache::AcknowledgedPawn + Offsets::RootComponent);
    }

    std::cout << "[+] SDK inicializado correctamente" << std::endl;
    return true;
}

void SDK::UpdateCamera()
{
    if (!Cache::PlayerController)
        return;

    uintptr_t cameraManager = data->intel_read<uintptr_t>(Cache::PlayerController + Offsets::PlayerCameraManager);
    if (!cameraManager)
        return;

    Cache::CameraManager = cameraManager;

    Cache::CameraCache = data->intel_read<FCameraCacheEntry>(cameraManager + Offsets::CameraCachePrivate);
    Cache::CameraLocation = Cache::CameraCache.POV.Location;
    Cache::CameraRotation = Cache::CameraCache.POV.Rotation;

    Cache::AcknowledgedPawn = data->intel_read<uintptr_t>(Cache::PlayerController + Offsets::AcknowledgedPawn);
    if (Cache::AcknowledgedPawn)
    {
        Cache::RootComponent = data->intel_read<uintptr_t>(Cache::AcknowledgedPawn + Offsets::RootComponent);
        Cache::LocalPlayerLocation = data->intel_read<FVector>(Cache::RootComponent + Offsets::RelativeLocation);
    }

    Cache::CameraCache.POV.FOV = Config::Misc::FovChanger;
}

// GET SHIPS

void SDK::GetEntitys()
{
    m_ProcessedActorsThisFrame.clear();

    std::vector<ShipData> tempShipList;
    std::vector<PlayerData> tempPlayerList;
    std::vector<ItemData> tempItemList;
    std::vector<HostileData> tempHostileList;

    tempShipList.reserve(34);
    tempPlayerList.reserve(50);
    tempItemList.reserve(3000);
    tempHostileList.reserve(100);

    if (!Cache::GWorld)
        return;

    FVector cameraPos = Cache::CameraLocation;

    uintptr_t Level = data->intel_read<uintptr_t>(Cache::GWorld + 0x1a0);
    int levelcount = data->intel_read<int>(Cache::GWorld + 0x1a0 + 0x8);

    for (int i = 0; i < 5; ++i)
    {
        uintptr_t LevelID = data->intel_read<uintptr_t>(Level + i * 0x8);
        if (!LevelID) continue;

        uintptr_t actors = data->intel_read<uintptr_t>(LevelID + 0xA0);
        int actorcount = data->intel_read<int>(LevelID + 0xA0 + 0x8);

        for (int j = 0; j < actorcount; ++j)
        {
            uintptr_t actor = data->intel_read<uintptr_t>(actors + j * 0x8);

            if (m_ProcessedActorsThisFrame.find(actor) != m_ProcessedActorsThisFrame.end())
                continue; // Ya procesado, skip

            m_ProcessedActorsThisFrame.insert(actor);

            int actorId = data->intel_read<int>(actor + Offsets::ActorId);

            std::string actorName = ReadName(actorId);

            uintptr_t rootComponent = data->intel_read<uintptr_t>(actor + Offsets::RootComponent);
            if (!rootComponent)
                continue;

            FVector location = data->intel_read<FVector>(rootComponent + Offsets::RelativeLocation);
            if (location.x == 0.0f && location.y == 0.0f && location.z == 0.0f)
                continue;

            float distanceUnreal = cameraPos.Distance(location);
            float distance = distanceUnreal / 100.0f;

            // SHIPS
            if (Config::ESP::Ships::Enabled)
            {
                bool isShip = false;
                std::string shipType = "";

                if (actorName.find("BP_SmallShipTemplate_C") != std::string::npos ||
                    actorName.find("BP_SmallShipNetProxy_C") != std::string::npos)
                {
                    isShip = true;
                    shipType = "Sloop";
                }
                else if (actorName == "BP_MediumShipTemplate_C" || actorName == "BP_MediumShipNetProxy_C")
                {
                    isShip = true;
                    shipType = "Brigantine";
                }
                else if (actorName == "BP_LargeShipTemplate_C" || actorName == "BP_LargeShipNetProxy_C")
                {
                    isShip = true;
                    shipType = "Galleon";
                }
                else if (actorName == "NetProxy_C")
                {
                    isShip = true;
                    shipType = "Far Ship";
                }

                if (isShip)
                {
                    if (distance > Config::ESP::Ships::MaxDistance || distance < 1.0f)
                        continue;

                    ShipData ship;
                    ship.Address = actor;
                    ship.Name = shipType;
                    ship.Location = location;
                    ship.Distance = distance;
                    ship.HoleCount = 0;
                    ship.WaterPercent = 0.0f;

                    if (distance < 600.0f && shipType != "Far Ship")
                    {
                        uintptr_t hullDamage = data->intel_read<uintptr_t>(actor + Offsets::HullDamage);
                        if (hullDamage)
                        {
                            // Leer agua
                            uintptr_t internalWater = data->intel_read<uintptr_t>(hullDamage + Offsets::InternalWater);
                            if (internalWater)
                            {
                                float waterAmount = data->intel_read<float>(internalWater + Offsets::WaterAmount);
                                float maxWater = data->intel_read<float>(internalWater + Offsets::InternalWaterParams + Offsets::MaxWaterAmount);

                                if (maxWater > 0.0f)
                                    ship.WaterPercent = (waterAmount / maxWater) * 100.0f;
                            }

                            uintptr_t zonesArrayAddr = hullDamage + Offsets::ActiveHullDamageZones;

                            uintptr_t zonesData = data->intel_read<uintptr_t>(zonesArrayAddr);
                            int zonesCount = data->intel_read<int>(zonesArrayAddr + 0x8);

                            // Validar count
                            if (zonesCount < 0 || zonesCount > 100)
                                zonesCount = 0;

                            ship.HoleCount = zonesCount;

                            for (int z = 0; z < zonesCount && z < 50; z++)
                            {
                                uintptr_t damageZone = data->intel_read<uintptr_t>(zonesData + (z * 0x8));

                                if (!damageZone || damageZone < 0x10000)
                                    continue;

                                // Leer SceneComponent
                                uintptr_t sceneComp = data->intel_read<uintptr_t>(damageZone + 0x450);

                                if (!sceneComp || sceneComp < 0x10000)
                                    continue;

                                // Leer ubicación
                                FVector zoneLocation = data->intel_read<FVector>(sceneComp + Offsets::RelativeLocation);

                                if (zoneLocation.x == 0.0f && zoneLocation.y == 0.0f && zoneLocation.z == 0.0f)
                                    continue;

                                // Leer damage level
                                int damageLevel = data->intel_read<int>(damageZone + Offsets::DamageLevel);
                                damageLevel = std::clamp(damageLevel, 1, 3);

                                // Agregar hole
                                HoleZoneData hole;
                                hole.Location = zoneLocation;
                                hole.DamageLevel = damageLevel;
                                ship.HoleZones.push_back(hole);
                            }
                        }
                    }

                    tempShipList.push_back(ship);
                    continue;
                }
            }

            // PLAYERS
            if (Config::ESP::Players::Enabled)
            {
                bool isPlayer = false;

                if (actorName == "BP_PlayerPirate_C" ||
                    actorName == "BP_PlayerPirate_2_C" ||
                    actorName.find("PlayerPirate") != std::string::npos)
                {
                    isPlayer = true;
                }

                if (isPlayer)
                {
                    if (distance > Config::ESP::Players::MaxDistance || distance < 1.0f)
                        continue;

                    uintptr_t mesh = data->intel_read<uintptr_t>(actor + Offsets::SkeletalMesh);
                    uintptr_t playerState = data->intel_read<uintptr_t>(actor + Offsets::PlayerState);

                    std::string playerName = "Unknown";
                    if (playerState)
                        playerName = ReadPlayerName(playerState);

                    float health = GetPlayerHealth(actor);
                    float maxHealth = GetPlayerMaxHealth(actor);

                    bool isCrewMate = false;
                    if (playerState)
                    {
                        int playerIdInt = data->intel_read<int>(playerState + Offsets::APlayerState_PlayerId);
                        uint64_t playerIdFromState = (uint64_t)playerIdInt;
                        isCrewMate = IsPlayerInCrew(playerIdFromState);
                    }

                    PlayerData player;
                    player.Address = actor;
                    player.Name = playerName;
                    player.Location = location;
                    player.Distance = distance;
                    player.Health = health;
                    player.MaxHealth = maxHealth;
                    player.Mesh = mesh;
                    player.IsCrewmate = isCrewMate;

                    tempPlayerList.push_back(player);
                    continue;
                }
            }

            // ITEMS (LOOT)
            if (Config::ESP::Items::Enabled)
            {
                ItemDefinitions::ItemInfo itemInfo;
                if (ItemDefinitions::GetItemInfo(actorName, itemInfo))
                {
                    bool shouldShow = false;
                    switch (itemInfo.Rarity)
                    {
                    case 0: // Common
                        shouldShow = Config::ESP::Items::ShowCommon;
                        break;
                    case 1: // Rare
                        shouldShow = Config::ESP::Items::ShowRare;
                        break;
                    case 2: // Legendary
                        shouldShow = Config::ESP::Items::ShowLegendary;
                        break;
                    case 3: // Mythical
                        shouldShow = Config::ESP::Items::ShowMythical;
                        break;
                    case 4: // Special
                        shouldShow = Config::ESP::Items::ShowSpecial;
                        break;
                    default:
                        shouldShow = false;
                        break;
                    }

                    if (!shouldShow)
                        continue;

                    if (distance > Config::ESP::Items::MaxDistance || distance < 1.0f)
                        continue;

                    ItemData item;
                    item.Address = actor;
                    item.Name = itemInfo.DisplayName;  // Display name del sistema
                    item.RawName = actorName;          // Nombre interno
                    item.Location = location;
                    item.Distance = distance;
                    item.Rarity = itemInfo.Rarity;

                    tempItemList.push_back(item);
                    continue;
                }
            }

            // HOSTILES (NPCS ENEMIGOS)
            if (Config::ESP::Hostiles::Enabled)
            {
                HostileDefinitions::HostileInfo hostileInfo;
                if (HostileDefinitions::GetHostileInfo(actorName, hostileInfo))
                {
                    bool shouldShow = false;

                    if (actorName.find("Skeleton") != std::string::npos ||
                        actorName.find("BP_Skeleton") != std::string::npos)
                    {
                        shouldShow = Config::ESP::Hostiles::ShowSkeletons;
                    }
                    else if (actorName.find("Phantom") != std::string::npos)
                    {
                        shouldShow = Config::ESP::Hostiles::ShowPhantoms;
                    }
                    else if (actorName.find("OceanCrawler") != std::string::npos)
                    {
                        shouldShow = Config::ESP::Hostiles::ShowOceanCrawlers;
                    }
                    else if (actorName.find("Siren") != std::string::npos)
                    {
                        shouldShow = Config::ESP::Hostiles::ShowSirens;
                    }
                    else if (actorName == "BP_Shark_C")
                    {
                        shouldShow = Config::ESP::Hostiles::ShowSharks;
                    }
                    else if (actorName == "BP_TinyShark_C")
                    {
                        shouldShow = Config::ESP::Hostiles::ShowMegalodon;
                    }
                    else if (actorName.find("Mermaid") != std::string::npos ||
                        actorName.find("LootStorage") != std::string::npos)
                    {
                        shouldShow = Config::ESP::Hostiles::ShowMermaids;
                    }
                    else
                    {
                        shouldShow = true;  // Mostrar otros hostiles por defecto
                    }

                    if (!shouldShow)
                        continue;

                    if (distance > Config::ESP::Hostiles::MaxDistance || distance < 1.0f)
                        continue;

                    uintptr_t mesh = data->intel_read<uintptr_t>(actor + Offsets::SkeletalMesh);

                    float health = GetHostileHealth(actor);
                    float maxHealth = GetHostileMaxHealth(actor);

                    HostileData hostile;
                    hostile.Address = actor;
                    hostile.Mesh = mesh;
                    hostile.Name = hostileInfo.DisplayName;  // Usar nombre definido
                    hostile.RawName = actorName;
                    hostile.Location = location;
                    hostile.Distance = distance;
                    hostile.Health = health;
                    hostile.MaxHealth = maxHealth;

                    tempHostileList.push_back(hostile);
                    continue;
                }
            }

        }
    }

    {
        std::lock_guard<std::mutex> lock(g_ShipListMutex);
        ShipList = std::move(tempShipList);
    }

    {
        std::lock_guard<std::mutex> lock(g_PlayerListMutex);
        PlayerList = std::move(tempPlayerList);
    }

    {
        std::lock_guard<std::mutex> lock(g_ItemListMutex);
        ItemList = std::move(tempItemList);
    }

    {
        std::lock_guard<std::mutex> lock(g_HostileListMutex);
        HostileList = std::move(tempHostileList);
    }
}

// GET PLAYERS

uint64_t SDK::GetLocalPlayerId()
{
    if (!Cache::LocalPlayer)
        return 0;

    uintptr_t playerController = data->intel_read<uintptr_t>(
        Cache::LocalPlayer + Offsets::PlayerController
    );
    if (!playerController)
        return 0;

    uintptr_t acknowledgedPawn = data->intel_read<uintptr_t>(
        playerController + Offsets::AcknowledgedPawn
    );
    if (!acknowledgedPawn)
        return 0;

    uintptr_t playerState = data->intel_read<uintptr_t>(
        acknowledgedPawn + Offsets::PlayerState
    );
    if (!playerState)
        return 0;

    int playerId = data->intel_read<int>(
        playerState + Offsets::APlayerState_PlayerId
    );

    return (uint64_t)playerId;
}

void SDK::UpdateCrewInfo()
{
    // Cuando mueres/respawneas, el pawn cambia y el PlayerId puede cambiar
    uint64_t currentPlayerId = GetLocalPlayerId();

    if (currentPlayerId == 0)
        return; // No hay jugador válido

    // Actualizar el cache (puede haber cambiado después de morir)
    Cache::LocalPlayerId = currentPlayerId;

    Cache::CrewMembers.clear();
    Cache::IsInCrew = false;

    if (!Cache::GWorld)
        return;

    uintptr_t gameState = data->intel_read<uintptr_t>(
        Cache::GWorld + Offsets::GameState
    );
    if (!gameState)
        return;

    uintptr_t crewService = data->intel_read<uintptr_t>(
        gameState + Offsets::CrewService
    );
    if (!crewService)
        return;

    uintptr_t crewsArrayAddr = crewService + Offsets::Crews;
    uintptr_t crews = data->intel_read<uintptr_t>(crewsArrayAddr);
    if (!crews)
        return;

    int crewCount = data->intel_read<int>(crewsArrayAddr + 0x8);
    if (crewCount <= 0 || crewCount > 100)
        return;

    for (int i = 0; i < crewCount; i++)
    {
        // Cada FCrew tiene tamaño definido en Offsets::FCrew_Size
        uintptr_t crew = crews + (i * Offsets::FCrew_Size);

        // Leer TArray<APlayerState*> Players
        uintptr_t playersArrayAddr = crew + Offsets::FCrew_Players;
        uintptr_t playersData = data->intel_read<uintptr_t>(playersArrayAddr);
        int playersCount = data->intel_read<int>(playersArrayAddr + 0x8);

        if (playersCount <= 0 || playersCount > 50)
            continue;

        bool foundOurCrew = false;
        std::vector<CrewMember> tempMembers;

        for (int p = 0; p < playersCount; p++)
        {
            uintptr_t playerState = data->intel_read<uintptr_t>(
                playersData + (p * 0x8)
            );

            if (!playerState || playerState < 0x10000)
                continue;

            int playerId = data->intel_read<int>(
                playerState + Offsets::APlayerState_PlayerId
            );

            if (playerId == 0)
                continue;

            std::string playerName = ReadPlayerName(playerState);
            if (playerName.empty())
                playerName = "Unknown Player";

            if (playerId == Cache::LocalPlayerId)
                foundOurCrew = true;

            // Guardar miembro
            CrewMember member;
            member.PlayerId = playerId;
            member.PlayerName = playerName;
            tempMembers.push_back(member);
        }

        if (foundOurCrew)
        {
            Cache::CrewMembers = tempMembers;
            Cache::IsInCrew = true;
            break;
        }
    }
}

bool SDK::IsPlayerInCrew(uint64_t playerId)
{
    if (!Cache::IsInCrew)
        return false;

    for (const auto& member : Cache::CrewMembers)
    {
        if (member.PlayerId == playerId)
            return true;
    }

    return false;
}


// GET HOSTILES

float SDK::GetHostileHealth(uintptr_t hostilePawn)
{
    if (!hostilePawn)
        return 0.0f;

    uintptr_t healthComponent = data->intel_read<uintptr_t>(hostilePawn + Offsets::HealthComponent);
    if (!healthComponent)
        return 100.0f;

    float health = data->intel_read<float>(healthComponent + Offsets::CurrentHealth);
    return health;
}

float SDK::GetHostileMaxHealth(uintptr_t hostilePawn)
{
    if (!hostilePawn)
        return 100.0f;

    uintptr_t healthComponent = data->intel_read<uintptr_t>(hostilePawn + Offsets::HealthComponent);
    if (!healthComponent)
        return 100.0f;

    float maxHealth = data->intel_read<float>(healthComponent + Offsets::MaxHealth);
    return maxHealth > 0.0f ? maxHealth : 100.0f;
}


// GET BONE WORLD POSITION

FVector SDK::GetBoneWorldPosition(uintptr_t mesh, int boneIndex)
{
    if (!mesh)
        return FVector(0, 0, 0);

    uintptr_t boneArray = data->intel_read<uintptr_t>(mesh + Offsets::BoneArray);
    if (!boneArray)
        return FVector(0, 0, 0);

    FTransform boneTransform = data->intel_read<FTransform>(boneArray + (boneIndex * sizeof(FTransform)));

    FTransform componentToWorld = data->intel_read<FTransform>(mesh + Offsets::ComponentToWorld);

    D3DMATRIX boneMatrix = boneTransform.ToMatrixWithScale();
    D3DMATRIX worldMatrix = componentToWorld.ToMatrixWithScale();

    D3DMATRIX finalMatrix = MatrixMultiplication(boneMatrix, worldMatrix);

    return FVector(finalMatrix._41, finalMatrix._42, finalMatrix._43);
}

bool SDK::GetBoneScreenPosition(uintptr_t mesh, int boneIndex, Vector2& screenPos)
{
    FVector boneWorldPos = GetBoneWorldPosition(mesh, boneIndex);

    if (boneWorldPos.x == 0.0f && boneWorldPos.y == 0.0f && boneWorldPos.z == 0.0f)
        return false;

    return WorldToScreen(boneWorldPos, screenPos);
}

// HELPER FUNCTIONS

std::string SDK::ReadPlayerName(uintptr_t playerState)
{
    if (!playerState)
        return "Unknown";

    uintptr_t nameData = data->intel_read<uintptr_t>(playerState + Offsets::PlayerName);
    int nameLength = data->intel_read<int>(playerState + Offsets::PlayerName + 0x8);

    if (!nameData || nameLength <= 0 || nameLength > 64)
        return "Player";

    wchar_t nameBuffer[65] = { 0 };
    driver::read_physical((PVOID)nameData, nameBuffer, nameLength * sizeof(wchar_t));

    std::wstring wstr(nameBuffer);
    std::string result(wstr.begin(), wstr.end());

    if (result.empty())
        return "Player";

    return result;
}

float SDK::GetPlayerHealth(uintptr_t playerPawn)
{
    if (!playerPawn)
        return 0.0f;

    uintptr_t healthComponent = data->intel_read<uintptr_t>(playerPawn + Offsets::HealthComponent);
    if (!healthComponent)
        return 100.0f;

    float health = data->intel_read<float>(healthComponent + Offsets::CurrentHealth);
    return health;
}

float SDK::GetPlayerMaxHealth(uintptr_t playerPawn)
{
    if (!playerPawn)
        return 100.0f;

    uintptr_t healthComponent = data->intel_read<uintptr_t>(playerPawn + Offsets::HealthComponent);
    if (!healthComponent)
        return 100.0f;

    float maxHealth = data->intel_read<float>(healthComponent + Offsets::MaxHealth);
    return maxHealth > 0.0f ? maxHealth : 100.0f;
}

bool SDK::WorldToScreen(const FVector& worldPos, Vector2& screenPos)
{
    FVector delta = worldPos - Cache::CameraLocation;

    float radPitch = Cache::CameraRotation.x * (M_PI / 180.0f);
    float radYaw = Cache::CameraRotation.y * (M_PI / 180.0f);
    float radRoll = Cache::CameraRotation.z * (M_PI / 180.0f);

    float SP = sinf(radPitch);
    float CP = cosf(radPitch);
    float SY = sinf(radYaw);
    float CY = cosf(radYaw);
    float SR = sinf(radRoll);
    float CR = cosf(radRoll);

    FVector axisX(CP * CY, CP * SY, SP);
    FVector axisY(SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -SR * CP);
    FVector axisZ(-(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP);

    FVector transformed;
    transformed.x = delta.x * axisY.x + delta.y * axisY.y + delta.z * axisY.z;
    transformed.y = delta.x * axisZ.x + delta.y * axisZ.y + delta.z * axisZ.z;
    transformed.z = delta.x * axisX.x + delta.y * axisX.y + delta.z * axisX.z;

    if (transformed.z < 1.0f)
        return false;

    float fov = Cache::CameraCache.POV.FOV;
    float screenCenterX = Cache::ScreenWidth / 2.0f;
    float screenCenterY = Cache::ScreenHeight / 2.0f;

    screenPos.x = screenCenterX + transformed.x * (screenCenterX / tanf(fov * M_PI / 360.0f)) / transformed.z;
    screenPos.y = screenCenterY - transformed.y * (screenCenterX / tanf(fov * M_PI / 360.0f)) / transformed.z;

    return true;
}

std::string SDK::GetActorName(uintptr_t actor)
{
    int nameIndex = data->intel_read<int>(actor + Offsets::ActorId);
    if (nameIndex < 1 || nameIndex > 500000)
        return "Unknown";

    return ReadName(nameIndex);
}

std::string SDK::ReadName(int nameIndex)
{
    uintptr_t nameBase = Cache::GNames ? Cache::GNames : (GetBaseAddress() + Offsets::GNames);

    const auto chunkOffset = (nameIndex / 0x4000) * 8;
    const auto chunkIndex = (nameIndex % 0x4000) * 8;

    uintptr_t nameChunk = data->intel_read<uintptr_t>(nameBase + chunkOffset);
    if (!nameChunk)
        return "";

    uintptr_t namePtr = data->intel_read<uintptr_t>(nameChunk + chunkIndex);
    if (!namePtr)
        return "";

    char nameBuffer[256] = { 0 };
    if (!driver::read_physical((PVOID)(namePtr + 0xC), nameBuffer, sizeof(nameBuffer)))
        return "";

    nameBuffer[255] = '\0';
    std::string result(nameBuffer);

    if (result.empty() || result == "None")
        return "";

    return result;
}

uintptr_t SDK::GetBaseAddress()
{
    return driver::get_base_address();
}

namespace WeaponModsCache
{
    inline uintptr_t LastWeaponAddress = 0;
    inline bool ModsApplied = false;
}

// START EXPLOITS THREAD
void SDK::StartExploitsThread()
{
    if (m_ExploitsRunning)
        return;

    m_ExploitsRunning = true;
    m_ExploitsThread = std::thread(&SDK::ExploitsLoop, this);
    m_ExploitsThread.detach();

    std::cout << "[+] Exploits thread started" << std::endl;
}

// EXPLOITS LOOP
void SDK::ExploitsLoop()
{
    while (m_ExploitsRunning)
    {
        try
        {

            if (!Cache::AcknowledgedPawn || Cache::AcknowledgedPawn < 0x10000 ||
                !Cache::PlayerController || Cache::PlayerController < 0x10000)
            {
                WeaponModsCache::LastWeaponAddress = 0;
                WeaponModsCache::ModsApplied = false;

                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                continue;
            }
            if (!Cache::AcknowledgedPawn || Cache::AcknowledgedPawn < 0x10000 ||
                !Cache::PlayerController || Cache::PlayerController < 0x10000)
            {
                WeaponModsCache::LastWeaponAddress = 0;
                WeaponModsCache::ModsApplied = false;

                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                continue;
            }

            if (Config::WeaponMods::QuickSwap || Config::WeaponMods::FastReload ||
                Config::WeaponMods::FastZoom || Config::WeaponMods::FastScope)
            {
                ApplyWeaponMods();
            }
            else
            {
                WeaponModsCache::ModsApplied = false;
            }

            /*if (Config::Misc::AirFreeze && !m_AirFreezeActive)
            {
                InitAirFreezeHook();
            }
            else if (!Config::Misc::AirFreeze && m_AirFreezeActive)
            {
                RemoveAirFreezeHook();
            }*/

            if (Config::Misc::NoFog)
            {
                DisableFog();
                m_WasNoFogActive = true;
            }
            else if (m_WasNoFogActive)
            {
                RestoreFog();
                m_WasNoFogActive = false;
            }

            if (Config::Misc::AlwaysDay)
            {
                ApplyAlwaysDay();
                m_WasAlwaysDayActive = true;
            }
            else if (m_WasAlwaysDayActive)
            {
                RestoreAlwaysDay();
                m_WasAlwaysDayActive = false;
            }

            if (Config::Misc::AirControl)
            {
                ApplyAirControl();
            }

            if (Config::Misc::WalkUnderwater)
            {
                ApplyWalkUnderwater(true);
                m_WasWalkUnderwaterActive = true;
            }
            else if (m_WasWalkUnderwaterActive)
            {
                ApplyOceanGlide(); // ApplyOceanGlide respeta ambas flags para ExitSwimmingDepth
                ApplyWalkUnderwater(false);
                m_WasWalkUnderwaterActive = false;
            }

            if (Config::Misc::OceanGlide)
            {
                ApplyOceanGlide();
                m_WasOceanGlideActive = true;
            }
            else if (m_WasOceanGlideActive)
            {
                ApplyOceanGlide();
                m_WasOceanGlideActive = false;
            }

            {
                uintptr_t idleAddr = Cache::PlayerController + Offsets::IdleDisconnectEnabled;
                bool currentValue = data->intel_read<bool>(idleAddr);

                if (Config::Misc::NoIdleKick)
                {
                    if (currentValue)
                    {
                        data->intel_write<bool>(idleAddr, false);
                    }
                }
                else
                {
                    if (!currentValue)
                    {
                        data->intel_write<bool>(idleAddr, true);
                    }
                }
            }
        }
        catch (...)
        {
     
        }

        if (Config::Misc::AirControl)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        else
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    }
}