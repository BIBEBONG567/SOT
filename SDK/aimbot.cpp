#include "SDK.h"
#include "../Core/Config.h"
#include "../Core/globals.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <thread>
#include <atomic>
#include <mutex>

namespace memoryk {
    inline uintptr_t NetConnection = 0x558;
    inline uintptr_t RotationInput = NetConnection + 0x8;
}

float SDK::GetDistanceToCenter(float x, float y)
{
    float centerX = Cache::ScreenWidth / 2.0f;
    float centerY = Cache::ScreenHeight / 2.0f;
    return sqrtf(powf(x - centerX, 2.0f) + powf(y - centerY, 2.0f));
}

inline float NormalizeAngle(float angle) {
    angle = fmodf(angle, 360.f);
    if (angle > 180.f) angle -= 360.f;
    if (angle < -180.f) angle += 360.f;
    return angle;
}

class memory_t {
public:
    inline bool memory_aim(FVector newpos) {
        if (!Cache::PlayerController)
            return false;
        data->intel_write<FVector>((uintptr_t)Cache::PlayerController + memoryk::RotationInput, newpos);
        return true;
    }

    inline FVector GetLocation(FVector Location) {
        return Location;
    }

    inline FVector CalcRotation(FVector& zaz, FVector& daz) {
        FVector delta;
        delta.x = daz.x - zaz.x;
        delta.y = daz.y - zaz.y;
        delta.z = daz.z - zaz.z;

        FVector ongle;
        float hpm = sqrtf(delta.x * delta.x + delta.y * delta.y);
        ongle.y = atan2f(delta.y, delta.x) * 57.295779513082f;
        ongle.x = (atan2f(delta.z, hpm) * 57.295779513082f) * -1.f;
        if (delta.x >= 0.f) {
            ongle.y += 180.f;
        }

        ongle.z = 0.f;
        return ongle;
    }

    inline FVector FindLookAtRotation(FVector& start, FVector& target) {
        FVector direction = target - start;
        float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
        if (length != 0.f) {
            direction = direction / length;
        }

        float yaw = atan2f(direction.y, direction.x) * 57.295779513082f;
        float pitch = atan2f(direction.z, sqrtf(direction.x * direction.x + direction.y * direction.y)) * 57.295779513082f;

        return FVector(pitch, yaw, 0.f);
    }

    inline FVector GetAimRotation(FVector aim_location) {
        FVector camera_location = Cache::CameraLocation;
        FVector camera_rotation = Cache::CameraRotation;

        FVector aim_rotation = FindLookAtRotation(camera_location, aim_location);
        FVector camera_rotation_vec(camera_rotation.x, camera_rotation.y, camera_rotation.z);
        aim_rotation = aim_rotation - camera_rotation_vec;

        aim_rotation.x = NormalizeAngle(aim_rotation.x);
        aim_rotation.y = NormalizeAngle(aim_rotation.y);
        aim_rotation.z = 0.f;

        return aim_rotation;
    }
};

inline memory_t mouse_memory;

inline void move_aim(FVector enemy_head_location) {
    if (enemy_head_location.x == 0.f && enemy_head_location.y == 0.f && enemy_head_location.z == 0.f)
        return;

    float AimSpeed = Config::Aimbot::Smoothing;
    if (AimSpeed < 1.0f) AimSpeed = 1.0f;

    FVector aim_delta = mouse_memory.GetAimRotation(enemy_head_location);

    FVector smoothed;
    smoothed.x = aim_delta.x / AimSpeed;
    smoothed.y = aim_delta.y / AimSpeed;
    smoothed.z = 0.f;

    mouse_memory.memory_aim(smoothed);
}


void SDK::StartAimbotThread()
{
    if (m_AimbotRunning)
        return;

    m_AimbotRunning = true;
    m_AimbotThread = std::thread(&SDK::AimbotLoop, this);
    m_AimbotThread.detach();

    std::cout << "[+] Aimbot thread started" << std::endl;
}

void SDK::StopAimbotThread()
{
    m_AimbotRunning = false;
}

struct AimCandidate
{
    FVector HeadPosition;
    float DistanceToCenter;
    float Distance3D;
    float Score;
};

// Score combinado: 70% cercan�a al centro (FOV), 30% distancia 3D. Menor = mejor objetivo.
inline float CalculateAimScore(float distToCenter, float distance3D, float maxDistance, float fovRadius)
{
    float normalizedFOV = distToCenter / fovRadius;
    float normalizedDist = distance3D / maxDistance;

    float score = (normalizedFOV * 0.7f) + (normalizedDist * 0.3f);

    return score;
}

void SDK::AimbotLoop()
{
    while (m_AimbotRunning)
    {
        try
        {

            // Silent Aim corre independiente del aimbot normal
            if (Config::SilentAim::Enabled)
            {
                ApplySilentAim();
            }

            if (Config::Aimbot::Enabled)
            {
                bool aimKeyPressed = (GetAsyncKeyState(Config::Aimbot::AimKey) & 0x8000) != 0;

                if (aimKeyPressed)
                {
                    AimCandidate bestCandidate;
                    bestCandidate.Score = FLT_MAX;
                    bool foundTarget = false;

                    if (Config::Aimbot::TargetPlayers)
                    {
                        for (auto& player : PlayerList)
                        {
                            if (player.Address == Cache::AcknowledgedPawn)
                                continue;

                            // Ignorar crew members si IgnoreTeammates est� activado
                            if (Config::Aimbot::IgnoreTeammates && player.IsCrewmate)
                                continue;

                            if (player.Distance > Config::Aimbot::MaxDistance)
                                continue;

                            if (player.Health <= 0.0f)
                                continue;

                            FVector target_pos = g_SDK->GetPredictedAimPosition(player);

                            switch (Config::Aimbot::AimBone)
                            {
                            case 1: target_pos.z -= 15.0f; break;  // Neck
                            case 2: target_pos.z -= 35.0f; break;  // Chest
                            default: break; // Head
                            }

                            Vector2 screenPos;
                            if (!WorldToScreen(target_pos, screenPos))
                                continue;

                            float distToCenter = GetDistanceToCenter(screenPos.x, screenPos.y);
                            if (distToCenter > Config::Aimbot::FOV)
                                continue;

                            float score = CalculateAimScore(
                                distToCenter,
                                player.Distance,
                                Config::Aimbot::MaxDistance,
                                Config::Aimbot::FOV
                            );

                            if (score < bestCandidate.Score)
                            {
                                bestCandidate.HeadPosition = target_pos;
                                bestCandidate.DistanceToCenter = distToCenter;
                                bestCandidate.Distance3D = player.Distance;
                                bestCandidate.Score = score;
                                foundTarget = true;
                            }
                        }
                    }

                    if (Config::Aimbot::TargetSkeletons)
                    {
                        for (auto& hostile : HostileList)
                        {
                            if (hostile.Distance > Config::Aimbot::MaxDistance)
                                continue;

                            if (hostile.Health <= 0.0f)
                                continue;

                            FVector target_pos = g_SDK->GetPredictedAimPosition(hostile);

                            switch (Config::Aimbot::AimBone)
                            {
                            case 1: target_pos.z -= 15.0f; break;  // Neck
                            case 2: target_pos.z -= 35.0f; break;  // Chest
                            default: break; // Head
                            }

                            Vector2 screenPos;
                            if (!WorldToScreen(target_pos, screenPos))
                                continue;

                            float distToCenter = GetDistanceToCenter(screenPos.x, screenPos.y);
                            if (distToCenter > Config::Aimbot::FOV)
                                continue;

                            float score = CalculateAimScore(
                                distToCenter,
                                hostile.Distance,
                                Config::Aimbot::MaxDistance,
                                Config::Aimbot::FOV
                            );

                            if (score < bestCandidate.Score)
                            {
                                bestCandidate.HeadPosition = target_pos;
                                bestCandidate.DistanceToCenter = distToCenter;
                                bestCandidate.Distance3D = hostile.Distance;
                                bestCandidate.Score = score;
                                foundTarget = true;
                            }
                        }
                    }

                    if (foundTarget)
                    {
                        move_aim(bestCandidate.HeadPosition);
                    }
                }
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        catch (...)
        {
        }
    }
}

bool SDK::IsSwimming()
{
    uint8_t mode = GetMovementMode();
    return (mode == 4); // MOVE_Swimming = 4
}

FVector SDK::GetTargetVelocity(uintptr_t targetPawn)
{
    if (!targetPawn || targetPawn < 0x10000)
        return FVector(0, 0, 0);

    uintptr_t movementComponent = data->intel_read<uintptr_t>(
        targetPawn + Offsets::AirControl::AthenaCharacterMovementComponent
    );

    if (!movementComponent || movementComponent < 0x10000)
        return FVector(0, 0, 0);

    FVector velocity = data->intel_read<FVector>(
        movementComponent + Offsets::AimPrediction::Velocity
    );

    return velocity;
}

FVector SDK::PredictTargetPosition(const FVector& currentPos, const FVector& velocity, float distanceUnreal, float distanceMeters)
{
    bool inWater = IsSwimming();

    float bulletSpeed = GetCurrentWeaponBulletSpeed();

    // En agua las balas son mucho m�s lentas
    if (inWater)
        bulletSpeed *= Offsets::AimPrediction::UnderwaterSpeedMultiplier;

    float minDist = inWater ?
        Offsets::AimPrediction::MinPredictionDistanceWater :
        Offsets::AimPrediction::MinPredictionDistanceLand;

    if (distanceMeters < minDist)
        return currentPos;

    float flightTime = distanceUnreal / bulletSpeed;

    // Limitar tiempo de vuelo para evitar predicciones extremas
    float maxFlightTime = inWater ? 2.0f : 0.5f;
    if (flightTime > maxFlightTime)
        flightTime = maxFlightTime;

    FVector predictedPos;
    predictedPos.x = currentPos.x + (velocity.x * flightTime);
    predictedPos.y = currentPos.y + (velocity.y * flightTime);
    predictedPos.z = currentPos.z + (velocity.z * flightTime);

    return predictedPos;
}

FVector SDK::GetPredictedAimPosition(const PlayerData& target)
{
    FVector velocity = GetTargetVelocity(target.Address);

    float distanceUnreal = target.Distance * 100.0f;

    FVector headPos = target.Location;
    headPos.z += 55.0f;

    float speed = sqrtf(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);
    if (speed < 50.0f)
        return headPos;

    return PredictTargetPosition(headPos, velocity, distanceUnreal, target.Distance);
}

FVector SDK::GetPredictedAimPosition(const HostileData& target)
{
    FVector velocity = GetTargetVelocity(target.Address);

    float distanceUnreal = target.Distance * 100.0f;

    FVector headPos = target.Location;
    headPos.z += 55.0f;

    float speed = sqrtf(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);
    if (speed < 50.0f)
        return headPos;

    return PredictTargetPosition(headPos, velocity, distanceUnreal, target.Distance);
}
