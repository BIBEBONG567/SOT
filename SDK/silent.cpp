#include "SDK.h"
#include "../Core/Config.h"
#include "../Core/globals.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <thread>
#include <atomic>
#include <mutex>

static inline float SilentNormalizeAngle(float angle)
{
    angle = fmodf(angle, 360.0f);
    if (angle > 180.0f) angle -= 360.0f;
    if (angle < -180.0f) angle += 360.0f;
    return angle;
}

bool SDK::IsTargetInFOV(const FVector& targetPos, const FVector& camLoc, const FVector& camRot, float fovLimit, float& outAngle)
{
    FVector delta;
    delta.x = targetPos.x - camLoc.x;
    delta.y = targetPos.y - camLoc.y;
    delta.z = targetPos.z - camLoc.z;

    float hyp = sqrtf(delta.x * delta.x + delta.y * delta.y);

    float targetPitch = atan2f(delta.z, hyp) * (180.0f / M_PI);
    float targetYaw = atan2f(delta.y, delta.x) * (180.0f / M_PI);

    float diffPitch = SilentNormalizeAngle(targetPitch - camRot.x);
    float diffYaw = SilentNormalizeAngle(targetYaw - camRot.y);

    outAngle = sqrtf(diffPitch * diffPitch + diffYaw * diffYaw);
    return (outAngle <= fovLimit);
}

bool SDK::IsSameCrewAsLocal(uintptr_t targetPawn)
{
    if (!targetPawn || targetPawn < 0x10000)
        return false;

    uintptr_t targetPlayerState = data->intel_read<uintptr_t>(targetPawn + Offsets::PlayerState);
    if (!targetPlayerState || targetPlayerState < 0x10000)
        return false;

    int targetPlayerId = data->intel_read<int>(targetPlayerState + Offsets::APlayerState_PlayerId);
    if (targetPlayerId == 0)
        return false;

    return IsPlayerInCrew((uint64_t)targetPlayerId);
}

float SDK::GetWeaponBulletSpeedFromReload()
{
    uintptr_t weapon = GetCurrentWeapon();
    if (!weapon || weapon < 0x10000)
        return 7000.0f;

    if (!IsProjectileWeapon(weapon))
        return 7000.0f;

    uintptr_t weaponParams = weapon + Offsets::AProjectileWeapon::WeaponParameters;
    float reloadDuration = data->intel_read<float>(weaponParams + Offsets::WeaponParameters::RecoilDuration);

    // Eye of Reach (Sniper): reloadDuration ~1.7s -> bulletSpeed 15000
    if (reloadDuration > 1.65f && reloadDuration < 1.75f)
        return 15000.0f;
    // Blunderbuss: reloadDuration ~2.1s -> bulletSpeed 10000
    else if (reloadDuration > 2.05f && reloadDuration < 2.15f)
        return 10000.0f;
    // Pistol: reloadDuration ~2.3s -> bulletSpeed 30000
    else if (reloadDuration > 2.25f && reloadDuration < 2.35f)
        return 30000.0f;

    float directSpeed = GetCurrentWeaponBulletSpeed();
    if (directSpeed > 1000.0f && directSpeed < 100000.0f)
        return directSpeed;

    return 7000.0f;
}

void SDK::CleanupTargetHistory()
{
    auto now = std::chrono::high_resolution_clock::now();
    for (auto it = m_TargetHistoryMap.begin(); it != m_TargetHistoryMap.end(); )
    {
        float timeSinceLastSeen = std::chrono::duration<float>(now - it->second.lastSeenTime).count();
        if (timeSinceLastSeen > 5.0f)
        {
            it = m_TargetHistoryMap.erase(it);
        }
        else
        {
            ++it;
        }
    }
}


void SDK::ApplySilentAim()
{
    if (!Config::SilentAim::Enabled)
        return;

    if (!Cache::PlayerController || Cache::PlayerController < 0x10000)
        return;

    if (!Cache::AcknowledgedPawn || Cache::AcknowledgedPawn < 0x10000)
        return;

    if (!Cache::CameraManager || Cache::CameraManager < 0x10000)
        return;

    bool keyPressed = (GetAsyncKeyState(Config::SilentAim::ActivationKey) & 0x8000) != 0;
    if (!keyPressed)
    {
        CleanupTargetHistory();
        return;
    }

    FVector camRot = Cache::CameraRotation;
    FVector camLoc = Cache::CameraLocation;

    uintptr_t bestTarget = 0;
    float bestAngle = Config::SilentAim::FOV;
    float bestDistance3D = FLT_MAX;  // Used for AnyAngle mode
    FVector bestTargetPos(0, 0, 0);
    bool bestIsPlayer = false;

    if (Config::SilentAim::TargetPlayers)
    {
        for (const auto& player : PlayerList)
        {
            if (player.Address == Cache::AcknowledgedPawn)
                continue;

            if (player.Health <= 0.0f)
                continue;

            if (player.Distance > Config::SilentAim::MaxDistance)
                continue;

            bool isSameCrew = player.IsCrewmate;

            if (isSameCrew && !Config::SilentAim::TargetTeammates)
                continue;

            if (!isSameCrew && !Config::SilentAim::TargetEnemies)
                continue;

            FVector targetPos = player.Location;
            targetPos.z += 55.0f;

            if (Config::SilentAim::SilentAimAnyAngle)
            {
                if (player.Distance < bestDistance3D)
                {
                    bestDistance3D = player.Distance;
                    bestTarget = player.Address;
                    bestTargetPos = targetPos;
                    bestIsPlayer = true;
                }
            }
            else
            {
                float angle = 0.0f;
                if (!IsTargetInFOV(targetPos, camLoc, camRot, Config::SilentAim::FOV, angle))
                    continue;

                if (angle < bestAngle)
                {
                    bestAngle = angle;
                    bestTarget = player.Address;
                    bestTargetPos = targetPos;
                    bestIsPlayer = true;
                }
            }
        }
    }

    if (Config::SilentAim::TargetSkeletons)
    {
        for (const auto& hostile : HostileList)
        {
            if (hostile.Health <= 0.0f)
                continue;

            if (hostile.Distance > Config::SilentAim::MaxDistance)
                continue;

            FVector targetPos = hostile.Location;
            targetPos.z += 55.0f;

            if (Config::SilentAim::SilentAimAnyAngle)
            {
                if (hostile.Distance < bestDistance3D)
                {
                    bestDistance3D = hostile.Distance;
                    bestTarget = hostile.Address;
                    bestTargetPos = targetPos;
                    bestIsPlayer = false;
                }
            }
            else
            {
                float angle = 0.0f;
                if (!IsTargetInFOV(targetPos, camLoc, camRot, Config::SilentAim::FOV, angle))
                    continue;

                if (angle < bestAngle)
                {
                    bestAngle = angle;
                    bestTarget = hostile.Address;
                    bestTargetPos = targetPos;
                    bestIsPlayer = false;
                }
            }
        }
    }

    if (!bestTarget)
    {
        CleanupTargetHistory();
        return;
    }

    FVector targetVel(0, 0, 0);

    if (Config::SilentAim::UsePrediction)
    {
        auto now = std::chrono::high_resolution_clock::now();
        auto& history = m_TargetHistoryMap[bestTarget];

        if (history.initialized)
        {
            float dt = std::chrono::duration<float>(now - history.lastSeenTime).count();

            if (dt > 0.001f && dt < 1.0f)
            {
                FVector rawVel;
                rawVel.x = (bestTargetPos.x - history.lastPos.x) / dt;
                rawVel.y = (bestTargetPos.y - history.lastPos.y) / dt;
                rawVel.z = (bestTargetPos.z - history.lastPos.z) / dt;

                float smooth = Config::SilentAim::PredictionSmoothing;
                float retain = 1.0f - smooth;

                history.velocity.x = (history.velocity.x * retain) + (rawVel.x * smooth);
                history.velocity.y = (history.velocity.y * retain) + (rawVel.y * smooth);
                history.velocity.z = (history.velocity.z * retain) + (rawVel.z * smooth);

                targetVel = history.velocity;
            }
        }

        history.lastPos = bestTargetPos;
        history.lastSeenTime = now;
        history.initialized = true;
    }

    FVector delta;
    delta.x = bestTargetPos.x - camLoc.x;
    delta.y = bestTargetPos.y - camLoc.y;
    delta.z = bestTargetPos.z - camLoc.z;

    float distance = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);

    float bulletSpeed = GetWeaponBulletSpeedFromReload();

    float timeToTarget = (bulletSpeed > 0.0f) ? (distance / bulletSpeed) : 0.0f;

    if (timeToTarget > 1.0f)
        timeToTarget = 1.0f;

    FVector predictedPos;
    predictedPos.x = bestTargetPos.x + (targetVel.x * timeToTarget);
    predictedPos.y = bestTargetPos.y + (targetVel.y * timeToTarget);
    predictedPos.z = bestTargetPos.z + (targetVel.z * timeToTarget);

    FVector deltaPredicted;
    deltaPredicted.x = predictedPos.x - camLoc.x;
    deltaPredicted.y = predictedPos.y - camLoc.y;
    deltaPredicted.z = predictedPos.z - camLoc.z;

    float hyp = sqrtf(deltaPredicted.x * deltaPredicted.x + deltaPredicted.y * deltaPredicted.y);

    FVector desiredRot;
    desiredRot.x = SilentNormalizeAngle(atan2f(deltaPredicted.z, hyp) * (180.0f / M_PI));
    desiredRot.y = SilentNormalizeAngle(atan2f(deltaPredicted.y, deltaPredicted.x) * (180.0f / M_PI));
    desiredRot.z = 0.0f;

    data->intel_write<FVector>(
        Cache::CameraManager + Offsets::CameraCachePrivate +
        offsetof(FCameraCacheEntry, POV) + offsetof(FMinimalViewInfo, Rotation),
        desiredRot
    );

    CleanupTargetHistory();
}