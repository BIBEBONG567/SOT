#pragma once
#include "../Core/globals.h"
#include "../Core/driver.h"
#include <string>
#include <thread>
#include <atomic>
#include <unordered_set>
#include <unordered_map>
#include <chrono>


namespace OutSDK {
    class UPatternScan {
    public:
        uintptr_t FindPattern(HANDLE hProcess, uintptr_t base, uintptr_t size,
            BYTE* sign, char* mask);
        bool DataCompare(BYTE* data, BYTE* sign, char* mask);
    };
}


struct FogBackupData
{
    float FogDensity;
    float FogMaxOpacity;
    float StartDistance;
    float FogHeightFalloff;
    float FogInscatteringColor[4];
    bool IsValid;
};

struct AlwaysDayBackupData
{
    bool IsFixedTimeOfDay;
    float FixedTimeOfDay;
    int FixedDay;
    bool IsValid;
};


class SDK
{
public:
    SDK() = default;
    ~SDK() = default;

    bool Initialize();
    void UpdateCamera();

    void GetEntitys();

    bool WorldToScreen(const FVector& worldPos, Vector2& screenPos);
    std::string GetActorName(uintptr_t actor);

    FVector GetBoneWorldPosition(uintptr_t mesh, int boneIndex);
    bool GetBoneScreenPosition(uintptr_t mesh, int boneIndex, Vector2& screenPos);

    void UpdateCrewInfo();
    bool IsPlayerInCrew(uint64_t playerId);
    uint64_t GetLocalPlayerId();

    void StartAimbotThread();
    void StopAimbotThread();
    void AimbotLoop();

    void ApplySilentAim();
    uintptr_t GetClosestActorToCrosshair(const FVector& camLoc, const FVector& camRot, float fovLimit);
    float GetWeaponBulletSpeedFromReload();
    void CleanupTargetHistory();

    void StartExploitsThread();
    void ExploitsLoop();

    void ApplyWeaponMods();
    uintptr_t GetCurrentWeapon();
    bool IsProjectileWeapon(uintptr_t item);
    void changeFov(float New);

    void DisableFog();
    void RestoreFog();
    void ApplyAlwaysDay();
    void RestoreAlwaysDay();

    void ApplyAirControl();
    void ApplyWalkUnderwater(bool enable);
    void ApplyOceanGlide();
    bool IsPlayerFalling();
    uint8_t GetMovementMode();
    FVector GetControlRotation();
    void SetControlInputVector(const FVector& input);

    EPlayerActivityType GetPlayerActivity();
    bool IsUsingCannon();
    bool IsUsingHarpoon();
    bool IsSwimming();

    float GetCurrentWeaponBulletSpeed();
    FVector GetTargetVelocity(uintptr_t targetPawn);
    FVector PredictTargetPosition(const FVector& currentPos, const FVector& velocity, float distanceUnreal, float distanceMeters);
    FVector GetPredictedAimPosition(const PlayerData& target);
    FVector GetPredictedAimPosition(const HostileData& target);

    uintptr_t GetOwnShip();
    ShipVelocityData GetShipVelocity(uintptr_t shipActor);
    uintptr_t GetShipMovementProxyActor(uintptr_t shipActor);

    struct CurrentCannonData
    {
        uintptr_t CannonAddress = 0;
        FVector CannonLocation;
        FVector CannonRotation;
        float ServerPitch = 0.0f;
        float ServerYaw = 0.0f;
        float ProjectileSpeed = 0.0f;
        float ProjectileGravityScale = 0.0f;
        float Gravity = 0.0f;
        bool IsValid = false;
    };

    struct TargetPrediction
    {
        FVector MastPosition;
        FVector HullPosition;
        std::vector<FVector> HolePositions;

        FVector ShipVelocity;
        FVector AngularVelocity;
        FVector CenterOfRotation;
        float TurnRadius;
        float TimeToImpact;

        bool IsRotating;
        bool IsMoving;
        bool IsValid;

        TargetPrediction()
            : TurnRadius(0.0f)
            , TimeToImpact(0.0f)
            , IsRotating(false)
            , IsMoving(false)
            , IsValid(false)
        {
        }
    };

    CurrentCannonData GetCurrentCannon();
    TargetPrediction CalculateCannonPrediction(const ShipData& targetShip, const CurrentCannonData& cannon);

    struct CannonPredictionCache
    {
        uintptr_t CurrentCannonAddress;
        uintptr_t CachedOwnShipAddress;
        SDK::CurrentCannonData CannonData;
        std::chrono::steady_clock::time_point LastCannonUpdate;
        std::chrono::steady_clock::time_point LastOwnShipUpdate;
        std::chrono::steady_clock::time_point LastSuccessfulPrediction;
        int ConsecutiveFailures;
        bool IsCannonValid;
        bool IsOwnShipValid;

        std::unordered_map<uintptr_t, std::chrono::steady_clock::time_point> BlacklistedShips;

        CannonPredictionCache()
            : CurrentCannonAddress(0)
            , CachedOwnShipAddress(0)
            , ConsecutiveFailures(0)
            , IsCannonValid(false)
            , IsOwnShipValid(false)
        {
        }
    };

    CannonPredictionCache m_CannonCache;

    void ResetCannonPredictionCache();
    void ResetAllCaches();
    bool ValidatePredictionResult(const TargetPrediction& pred, const ShipData& ship);
    void BlacklistShip(uintptr_t shipAddress, float durationSeconds = 5.0f);
    bool IsShipBlacklisted(uintptr_t shipAddress);
    void CleanupBlacklist();

    bool DetectGameVersion();
    bool UpdateOffsetsFromSignatures();


    std::string ReadNameByIndex(int32_t nameIndex)
    {
        return ReadName(static_cast<int>(nameIndex));
    }


    std::unordered_map<uintptr_t, TargetHistory> m_TargetHistoryMap;


private:
    uintptr_t GetBaseAddress();
    std::string ReadName(int nameIndex);
    std::string ReadPlayerName(uintptr_t playerState);

    float GetPlayerHealth(uintptr_t playerPawn);
    float GetPlayerMaxHealth(uintptr_t playerPawn);
    float GetHostileHealth(uintptr_t hostilePawn);
    float GetHostileMaxHealth(uintptr_t hostilePawn);

    //bool      m_AirFreezeActive = false;
    //uintptr_t m_AirFreezeHookAddr = 0;   // dirección donde hookeamos (para debug)

    float GetDistanceToCenter(float x, float y);
    PlayerData* GetBestTarget();
    HostileData* GetBestHostileTarget();
    FVector GetBonePosition(uintptr_t mesh, int boneIndex);
    FVector NormalizeAngle(float angle);
    FVector CalcRotation(const FVector& from, const FVector& to);
    FVector FindLookAtRotation(const FVector& start, const FVector& target);
    FVector GetAimRotation(const FVector& aimLocation);
    void MoveTowardTarget(const FVector& targetLocation);
    void AimMemory(const FVector& rotationDelta);

    bool IsTargetInFOV(const FVector& targetPos, const FVector& camLoc, const FVector& camRot, float fovLimit, float& outAngle);
    bool IsSameCrewAsLocal(uintptr_t targetPawn);

    bool BackupFogValues(uintptr_t fogComponent, FogBackupData& backup);
    void RestoreFogValues(uintptr_t fogComponent, const FogBackupData& backup);
    void CheckWorldChange();

    bool BackupAlwaysDayValues(uintptr_t controller, AlwaysDayBackupData& backup);
    void RestoreAlwaysDayValues(uintptr_t controller, const AlwaysDayBackupData& backup);

    uintptr_t m_CachedOwnShip = 0;

    uintptr_t m_CachedLightingController = 0;
    std::chrono::steady_clock::time_point m_LastFogUpdate;
    std::vector<uintptr_t> m_LightingControllers;
    std::chrono::steady_clock::time_point m_LastLightingScan;

    std::unordered_map<uintptr_t, FogBackupData> m_OriginalFogValues;
    std::unordered_map<uintptr_t, FogBackupData> m_OriginalUnderwaterFogValues;
    std::unordered_map<uintptr_t, AlwaysDayBackupData> m_OriginalAlwaysDayValues;

    uintptr_t m_LastGWorld = 0;
    bool m_WasNoFogActive = false;
    bool m_WasAlwaysDayActive = false;
    bool m_WasOceanGlideActive = false;
    bool m_WasWalkUnderwaterActive = false;

    std::atomic<bool> m_AimbotRunning{ false };
    std::atomic<bool> m_ExploitsRunning{ false };
    std::thread m_AimbotThread;
    std::thread m_ExploitsThread;

    std::unordered_set<uintptr_t> m_ProcessedActorsThisFrame;
};

inline SDK* g_SDK = new SDK();