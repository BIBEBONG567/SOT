#include "SDK.h"
#include "../Core/Config.h"
#include "../Core/globals.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <thread>
#include <atomic>
#include <mutex>

extern std::mutex g_ShipListMutex;
extern std::mutex g_PlayerListMutex;
extern std::mutex g_ItemListMutex;
extern std::mutex g_HostileListMutex;


uintptr_t SDK::GetShipMovementProxyActor(uintptr_t shipActor)
{
    if (!shipActor || shipActor < 0x10000)
        return 0;

    uintptr_t movementProxyComponent = data->intel_read<uintptr_t>(
        shipActor + Offsets::CannonPrediction::ShipMovementProxyComponent
    );

    if (!movementProxyComponent || movementProxyComponent < 0x10000)
        return 0;

    uintptr_t childActor = data->intel_read<uintptr_t>(
        movementProxyComponent + Offsets::CannonPrediction::ChildActor
    );

    if (!childActor || childActor < 0x10000 || childActor > 0x7FFFFFFFFFFF)
        return 0;

    return childActor;
}

ShipVelocityData SDK::GetShipVelocity(uintptr_t shipActor)
{
    ShipVelocityData result;
    result.IsValid = false;

    if (!shipActor || shipActor < 0x10000)
        return result;

    uintptr_t proxyActor = GetShipMovementProxyActor(shipActor);

    if (!proxyActor || proxyActor < 0x10000)
        return result;

    uintptr_t repMovementAddr = proxyActor + Offsets::CannonPrediction::ProxyReplicatedMovement;

    if (repMovementAddr < 0x10000 || repMovementAddr > 0x7FFFFFFFFFFF)
        return result;

    FRepMovement repMovement;
    memset(&repMovement, 0, sizeof(FRepMovement));

    if (!driver::read_physical(
        (PVOID)repMovementAddr,
        &repMovement,
        sizeof(FRepMovement)))
    {
        return result;
    }

    result.LinearVelocity = repMovement.LinearVelocity;
    result.AngularVelocity = repMovement.AngularVelocity;
    result.Rotation = repMovement.Rotation;
    result.Location = repMovement.Location;

    // Validar valores - check NaN para cada componente
    if (std::isnan(result.LinearVelocity.x) || std::isnan(result.LinearVelocity.y) || std::isnan(result.LinearVelocity.z))
        return result;

    if (std::isnan(result.AngularVelocity.x) || std::isnan(result.AngularVelocity.y) || std::isnan(result.AngularVelocity.z))
        return result;

    float speed = sqrtf(
        result.LinearVelocity.x * result.LinearVelocity.x +
        result.LinearVelocity.y * result.LinearVelocity.y +
        result.LinearVelocity.z * result.LinearVelocity.z
    );

    if (speed < 50000.0f && !std::isnan(speed) && !std::isinf(speed))
    {
        result.IsValid = true;
    }

    return result;
}


uintptr_t SDK::GetOwnShip()
{
    using namespace std::chrono;

    if (m_CannonCache.IsOwnShipValid && m_CannonCache.CachedOwnShipAddress != 0)
    {
        auto now = steady_clock::now();
        auto elapsed = duration_cast<seconds>(now - m_CannonCache.LastOwnShipUpdate);

        if (elapsed.count() < 10)
        {
            uintptr_t test = data->intel_read<uintptr_t>(m_CannonCache.CachedOwnShipAddress);
            if (test != 0 && test > 0x10000 && test < 0x7FFFFFFFFFFF)
            {
                return m_CannonCache.CachedOwnShipAddress;
            }
        }

        m_CannonCache.IsOwnShipValid = false;
        m_CannonCache.CachedOwnShipAddress = 0;
    }

    if (!Cache::AcknowledgedPawn || Cache::AcknowledgedPawn < 0x10000)
        return 0;

    if (!Cache::LocalPlayerLocation.x && !Cache::LocalPlayerLocation.y)
        return 0;

    uintptr_t foundShip = 0;
    float minDistance = 15.0f;

    std::vector<ShipData> shipCopy;
    {
        std::unique_lock<std::mutex> lock(g_ShipListMutex, std::try_to_lock);
        if (lock.owns_lock())
        {
            shipCopy = ShipList;
        }
        else
        {
            return m_CachedOwnShip;
        }
    }

    for (const auto& ship : shipCopy)
    {
        if (ship.Name == "Far Ship")
            continue;

        float distanceMeters = ship.Location.Distance(Cache::LocalPlayerLocation) / 100.0f;

        if (distanceMeters < minDistance)
        {
            uintptr_t trackerComponent = data->intel_read<uintptr_t>(ship.Address + 0x07E8);

            if (trackerComponent && trackerComponent > 0x10000 && trackerComponent < 0x7FFFFFFFFFFF)
            {
                foundShip = ship.Address;
                minDistance = distanceMeters;
            }
        }
    }

    if (foundShip != 0)
    {
        m_CannonCache.CachedOwnShipAddress = foundShip;
        m_CannonCache.IsOwnShipValid = true;
        m_CannonCache.LastOwnShipUpdate = steady_clock::now();
        m_CachedOwnShip = foundShip;

        return foundShip;
    }

    return 0;
}

SDK::CurrentCannonData SDK::GetCurrentCannon()
{
    using namespace std::chrono;

    CurrentCannonData cannonData;
    cannonData.IsValid = false;

    try
    {
        EPlayerActivityType activity = GetPlayerActivity();

        if (activity != EPlayerActivityType::Cannon)
        {
            m_CannonCache.IsCannonValid = false;
            m_CannonCache.CurrentCannonAddress = 0;
            return cannonData;
        }

        if (m_CannonCache.IsCannonValid && m_CannonCache.CurrentCannonAddress != 0)
        {
            auto now = steady_clock::now();
            auto elapsed = duration_cast<milliseconds>(now - m_CannonCache.LastCannonUpdate);

            if (elapsed.count() < 500)
            {
                uintptr_t test = data->intel_read<uintptr_t>(m_CannonCache.CurrentCannonAddress);
                if (test != 0 && test > 0x10000 && test < 0x7FFFFFFFFFFF)
                {
                    uintptr_t rootComp = data->intel_read<uintptr_t>(m_CannonCache.CurrentCannonAddress + Offsets::RootComponent);
                    if (rootComp && rootComp > 0x10000 && rootComp < 0x7FFFFFFFFFFF)
                    {
                        m_CannonCache.CannonData.CannonLocation = data->intel_read<FVector>(rootComp + Offsets::RelativeLocation);
                        m_CannonCache.CannonData.CannonRotation = data->intel_read<FVector>(rootComp + Offsets::RelativeRotation);
                    }
                    return m_CannonCache.CannonData;
                }
            }

            m_CannonCache.IsCannonValid = false;
        }

        if (!Cache::GWorld)
            return cannonData;

        FVector cameraPos = Cache::CameraLocation;

        // Validar posición de cámara
        if (cameraPos.x == 0.0f && cameraPos.y == 0.0f && cameraPos.z == 0.0f)
            return cannonData;

        float closestDistance = 1000.0f;
        uintptr_t closestCannon = 0;

        uintptr_t Level = data->intel_read<uintptr_t>(Cache::GWorld + 0x1a0);
        if (!Level || Level < 0x10000 || Level > 0x7FFFFFFFFFFF)
            return cannonData;

        int levelcount = data->intel_read<int>(Cache::GWorld + 0x1a0 + 0x8);

        if (levelcount <= 0 || levelcount > 50)
            levelcount = 5;
        if (levelcount > 10)
            levelcount = 10;

        for (int i = 0; i < levelcount; ++i)
        {
            uintptr_t LevelID = data->intel_read<uintptr_t>(Level + i * 0x8);
            if (!LevelID || LevelID < 0x10000 || LevelID > 0x7FFFFFFFFFFF)
                continue;

            uintptr_t actors = data->intel_read<uintptr_t>(LevelID + 0xA0);
            if (!actors || actors < 0x10000 || actors > 0x7FFFFFFFFFFF)
                continue;

            int actorcount = data->intel_read<int>(LevelID + 0xA0 + 0x8);

            if (actorcount <= 0 || actorcount > 100000)
                continue;

            for (int j = 0; j < actorcount; ++j)
            {
                uintptr_t actor = data->intel_read<uintptr_t>(actors + j * 0x8);
                if (!actor || actor < 0x10000 || actor > 0x7FFFFFFFFFFF)
                    continue;

                int actorId = data->intel_read<int>(actor + Offsets::ActorId);
                if (actorId <= 0 || actorId > 500000)
                    continue;

                std::string actorName = ReadName(actorId);

                if (actorName.empty())
                    continue;

                bool isCannon = false;
                if (actorName.find("Cannon") != std::string::npos ||
                    actorName.find("BP_Cannon") != std::string::npos)
                {
                    isCannon = true;
                }

                if (isCannon)
                {
                    uintptr_t rootComponent = data->intel_read<uintptr_t>(actor + Offsets::RootComponent);
                    if (!rootComponent || rootComponent < 0x10000 || rootComponent > 0x7FFFFFFFFFFF)
                        continue;

                    FVector location = data->intel_read<FVector>(rootComponent + Offsets::RelativeLocation);
                    if (location.x == 0.0f && location.y == 0.0f && location.z == 0.0f)
                        continue;

                    // Validar NaN
                    if (std::isnan(location.x) || std::isnan(location.y) || std::isnan(location.z))
                        continue;

                    float distance = cameraPos.Distance(location);

                    if (std::isnan(distance) || std::isinf(distance))
                        continue;

                    if (distance < closestDistance)
                    {
                        closestDistance = distance;
                        closestCannon = actor;
                    }
                }
            }
        }

        if (!closestCannon)
            return cannonData;

        cannonData.CannonAddress = closestCannon;

        uintptr_t rootComponent = data->intel_read<uintptr_t>(closestCannon + Offsets::RootComponent);
        if (rootComponent && rootComponent > 0x10000 && rootComponent < 0x7FFFFFFFFFFF)
        {
            cannonData.CannonLocation = data->intel_read<FVector>(rootComponent + Offsets::RelativeLocation);
            cannonData.CannonRotation = data->intel_read<FVector>(rootComponent + Offsets::RelativeRotation);
        }
        else
        {
            return cannonData;
        }

        cannonData.ServerPitch = data->intel_read<float>(closestCannon + 0x07B8);
        cannonData.ServerYaw = data->intel_read<float>(closestCannon + 0x07BC);
        cannonData.ProjectileSpeed = data->intel_read<float>(closestCannon + 0x05AC);
        cannonData.ProjectileGravityScale = data->intel_read<float>(closestCannon + 0x05B0);

        if (std::isnan(cannonData.ProjectileSpeed) || std::isinf(cannonData.ProjectileSpeed) ||
            cannonData.ProjectileSpeed <= 0.0f || cannonData.ProjectileSpeed > 1000000.0f)
        {
            return cannonData;
        }

        if (std::isnan(cannonData.ProjectileGravityScale) || std::isinf(cannonData.ProjectileGravityScale) ||
            cannonData.ProjectileGravityScale <= 0.0f || cannonData.ProjectileGravityScale > 100.0f)
        {
            return cannonData;
        }

        cannonData.ProjectileSpeed = cannonData.ProjectileSpeed / 100.0f;
        cannonData.Gravity = 981.0f * cannonData.ProjectileGravityScale / 100.0f;

        cannonData.IsValid = true;

        m_CannonCache.CurrentCannonAddress = closestCannon;
        m_CannonCache.CannonData = cannonData;
        m_CannonCache.IsCannonValid = true;
        m_CannonCache.LastCannonUpdate = steady_clock::now();

        return cannonData;
    }
    catch (...)
    {
        m_CannonCache.IsCannonValid = false;
        m_CannonCache.CurrentCannonAddress = 0;
        return cannonData;
    }
}


SDK::TargetPrediction SDK::CalculateCannonPrediction(const ShipData& targetShip, const CurrentCannonData& cannon)
{
    TargetPrediction prediction;
    prediction.IsValid = false;

    if (!cannon.IsValid)
        return prediction;

    try
    {
        // Validar dirección del barco objetivo
        if (!targetShip.Address || targetShip.Address < 0x10000)
            return prediction;

        // Obtener velocidad del barco objetivo
        ShipVelocityData shipVel = GetShipVelocity(targetShip.Address);

        if (!shipVel.IsValid)
        {
            prediction.HullPosition = targetShip.Location;
            prediction.MastPosition = targetShip.Location;
            prediction.MastPosition.z += 1000.0f;
            prediction.IsValid = true;
            prediction.IsMoving = false;
            prediction.IsRotating = false;
            prediction.TimeToImpact = 0.0f;
            return prediction;
        }

        // Obtener velocidad de nuestro barco
        uintptr_t ownShip = GetOwnShip();
        ShipVelocityData ownShipVel;
        if (ownShip)
        {
            ownShipVel = GetShipVelocity(ownShip);
        }

        // Calcular velocidad relativa
        FVector relativeVelocity;
        relativeVelocity.x = shipVel.LinearVelocity.x - (ownShipVel.IsValid ? ownShipVel.LinearVelocity.x : 0.0f);
        relativeVelocity.y = shipVel.LinearVelocity.y - (ownShipVel.IsValid ? ownShipVel.LinearVelocity.y : 0.0f);
        relativeVelocity.z = shipVel.LinearVelocity.z - (ownShipVel.IsValid ? ownShipVel.LinearVelocity.z : 0.0f);

        // Convertir a m/s
        relativeVelocity.x /= 100.0f;
        relativeVelocity.y /= 100.0f;
        relativeVelocity.z /= 100.0f;

        // Validar NaN
        if (std::isnan(relativeVelocity.x) || std::isnan(relativeVelocity.y) || std::isnan(relativeVelocity.z))
            return prediction;

        prediction.ShipVelocity = relativeVelocity;
        prediction.AngularVelocity = shipVel.AngularVelocity;

        float speedMS = sqrtf(relativeVelocity.x * relativeVelocity.x +
            relativeVelocity.y * relativeVelocity.y);

        prediction.IsMoving = (speedMS > 0.5f);

        float angularVelZ = shipVel.AngularVelocity.z * (M_PI / 180.0f);

        float absAngularVel = std::abs(angularVelZ);
        float potentialRadius = (absAngularVel > 0.001f) ? (speedMS / absAngularVel) : 99999.0f;

        bool useCircularPrediction = (absAngularVel > 0.00873f) &&
            (potentialRadius > 30.0f) &&
            (potentialRadius < 500.0f) &&
            prediction.IsMoving;

        prediction.IsRotating = useCircularPrediction;

        if (useCircularPrediction)
        {
            prediction.TurnRadius = potentialRadius;

            float actualHeading = atan2f(relativeVelocity.y, relativeVelocity.x);
            bool turningLeft = angularVelZ > 0.0f;
            float centerAngle = turningLeft ? (actualHeading + M_PI / 2.0f) : (actualHeading - M_PI / 2.0f);

            prediction.CenterOfRotation.x = targetShip.Location.x + prediction.TurnRadius * cosf(centerAngle) * 100.0f;
            prediction.CenterOfRotation.y = targetShip.Location.y + prediction.TurnRadius * sinf(centerAngle) * 100.0f;
            prediction.CenterOfRotation.z = targetShip.Location.z;
        }

        FVector targetPosition = targetShip.Location;
        float timeToTarget = 0.0f;
        bool calculationSucceeded = false;

        const int MAX_ITERATIONS = 5;
        const float CONVERGENCE_THRESHOLD = 5.0f;

        for (int iteration = 0; iteration < MAX_ITERATIONS; iteration++)
        {
            FVector cannonToTarget;
            cannonToTarget.x = targetPosition.x - cannon.CannonLocation.x;
            cannonToTarget.y = targetPosition.y - cannon.CannonLocation.y;
            cannonToTarget.z = targetPosition.z - cannon.CannonLocation.z;

            float horizontalDistance = sqrtf(cannonToTarget.x * cannonToTarget.x +
                cannonToTarget.y * cannonToTarget.y) / 100.0f;

            float verticalDistance = cannonToTarget.z / 100.0f;

            if (std::isnan(horizontalDistance) || std::isnan(verticalDistance))
                break;

            float v = cannon.ProjectileSpeed;
            float g = cannon.Gravity;
            float x = horizontalDistance;
            float y = verticalDistance;

            if (x < 1.0f)
                x = 1.0f;

            float v2 = v * v;
            float v4 = v2 * v2;
            float discriminant = v4 - g * (g * x * x + 2 * y * v2);

            if (discriminant < 0)
            {
                if (prediction.IsRotating && iteration == 0)
                {
                    prediction.IsRotating = false;
                    targetPosition = targetShip.Location;
                    continue;
                }

                float estimatedTime = horizontalDistance / v;
                if (estimatedTime > 10.0f)
                    return prediction;

                timeToTarget = estimatedTime;
                calculationSucceeded = true;
                break;
            }

            float sqrtDisc = sqrtf(discriminant);
            if (std::isnan(sqrtDisc))
                break;

            float denominator = g * x;
            if (std::abs(denominator) < 0.001f)
                break;

            float angle = atanf((v2 - sqrtDisc) / denominator);

            if (std::isnan(angle))
                break;

            float lateralVelocity = v * cosf(angle);

            if (lateralVelocity < 1.0f)
                lateralVelocity = 1.0f;

            float newTimeToTarget = horizontalDistance / lateralVelocity;

            if (std::isnan(newTimeToTarget) || std::isinf(newTimeToTarget))
                break;

            if (newTimeToTarget > 15.0f)
                newTimeToTarget = 15.0f;
            if (newTimeToTarget < 0.0f)
                newTimeToTarget = 0.1f;

            FVector futurePosition;

            if (prediction.IsRotating)
            {
                float dx = targetShip.Location.x - prediction.CenterOfRotation.x;
                float dy = targetShip.Location.y - prediction.CenterOfRotation.y;
                float initialAngle = atan2f(dy, dx);

                float futureAngle = initialAngle + angularVelZ * newTimeToTarget;

                futurePosition.x = prediction.CenterOfRotation.x + prediction.TurnRadius * cosf(futureAngle) * 100.0f;
                futurePosition.y = prediction.CenterOfRotation.y + prediction.TurnRadius * sinf(futureAngle) * 100.0f;
                futurePosition.z = targetShip.Location.z + relativeVelocity.z * newTimeToTarget * 100.0f;
            }
            else
            {
                futurePosition.x = targetShip.Location.x + relativeVelocity.x * newTimeToTarget * 100.0f;
                futurePosition.y = targetShip.Location.y + relativeVelocity.y * newTimeToTarget * 100.0f;
                futurePosition.z = targetShip.Location.z + relativeVelocity.z * newTimeToTarget * 100.0f;
            }

            if (std::isnan(futurePosition.x) || std::isnan(futurePosition.y) || std::isnan(futurePosition.z))
                break;

            float deltaX = futurePosition.x - targetPosition.x;
            float deltaY = futurePosition.y - targetPosition.y;
            float deltaZ = futurePosition.z - targetPosition.z;
            float delta = sqrtf(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);

            targetPosition = futurePosition;
            timeToTarget = newTimeToTarget;
            calculationSucceeded = true;

            if (delta < CONVERGENCE_THRESHOLD)
                break;
        }

        if (!calculationSucceeded)
            return prediction;

        prediction.TimeToImpact = timeToTarget;

        float dropComp = 0.5f * cannon.Gravity * timeToTarget * timeToTarget * 100.0f;

        if (std::isnan(dropComp))
            return prediction;

        prediction.HullPosition = targetPosition;
        prediction.HullPosition.z += dropComp;

        if (targetShip.Name == "Sloop")
            prediction.HullPosition.z -= 100.0f;
        else if (targetShip.Name == "Brigantine")
            prediction.HullPosition.z += 40.0f;
        else if (targetShip.Name == "Galleon")
            prediction.HullPosition.z -= 400.0f;

        prediction.MastPosition = targetPosition;
        prediction.MastPosition.z += 1000.0f + dropComp;

        for (const auto& hole : targetShip.HoleZones)
        {
            FVector futureHolePos;

            FVector holeOffset;
            holeOffset.x = hole.Location.x - targetShip.Location.x;
            holeOffset.y = hole.Location.y - targetShip.Location.y;
            holeOffset.z = hole.Location.z - targetShip.Location.z;

            if (prediction.IsRotating)
            {
                float rotationAngle = angularVelZ * timeToTarget;
                float cosA = cosf(rotationAngle);
                float sinA = sinf(rotationAngle);

                FVector rotatedOffset;
                rotatedOffset.x = holeOffset.x * cosA - holeOffset.y * sinA;
                rotatedOffset.y = holeOffset.x * sinA + holeOffset.y * cosA;
                rotatedOffset.z = holeOffset.z;

                futureHolePos.x = targetPosition.x + rotatedOffset.x;
                futureHolePos.y = targetPosition.y + rotatedOffset.y;
                futureHolePos.z = targetPosition.z + rotatedOffset.z;
            }
            else
            {
                futureHolePos.x = targetPosition.x + holeOffset.x;
                futureHolePos.y = targetPosition.y + holeOffset.y;
                futureHolePos.z = targetPosition.z + holeOffset.z;
            }

            futureHolePos.z += dropComp;
            prediction.HolePositions.push_back(futureHolePos);
        }

        prediction.IsValid = true;
        return prediction;
    }
    catch (...)
    {
        return prediction;
    }
}


void SDK::ResetCannonPredictionCache()
{
    m_CannonCache.CurrentCannonAddress = 0;
    m_CannonCache.CachedOwnShipAddress = 0;
    m_CannonCache.IsCannonValid = false;
    m_CannonCache.IsOwnShipValid = false;
    m_CannonCache.ConsecutiveFailures = 0;
    m_CannonCache.BlacklistedShips.clear();
    m_CachedOwnShip = 0;
}

void SDK::ResetAllCaches()
{
    ResetCannonPredictionCache();

    m_CachedOwnShip = 0;

    m_CachedLightingController = 0;
    m_LightingControllers.clear();

    m_ProcessedActorsThisFrame.clear();

    m_TargetHistoryMap.clear();

    {
        std::lock_guard<std::mutex> lock(g_ShipListMutex);
        ShipList.clear();
    }
    {
        std::lock_guard<std::mutex> lock(g_PlayerListMutex);
        PlayerList.clear();
    }
    {
        std::lock_guard<std::mutex> lock(g_ItemListMutex);
        ItemList.clear();
    }
    {
        std::lock_guard<std::mutex> lock(g_HostileListMutex);
        HostileList.clear();
    }

    Cache::CannonPredictionPoints.clear();
    Cache::IsUsingCannon = false;
    Cache::OwnShip = 0;

    std::cout << "[ResetAllCaches] All caches and entity lists cleared" << std::endl;
}

bool SDK::ValidatePredictionResult(const TargetPrediction& pred, const ShipData& ship)
{
    if (!pred.IsValid)
        return false;

    if (std::isnan(pred.HullPosition.x) || std::isnan(pred.HullPosition.y) || std::isnan(pred.HullPosition.z))
        return false;

    if (std::isnan(pred.MastPosition.x) || std::isnan(pred.MastPosition.y) || std::isnan(pred.MastPosition.z))
        return false;

    if (pred.HullPosition.x == 0.0f && pred.HullPosition.y == 0.0f && pred.HullPosition.z == 0.0f)
        return false;

    if (pred.MastPosition.x == 0.0f && pred.MastPosition.y == 0.0f && pred.MastPosition.z == 0.0f)
        return false;

    if (pred.TimeToImpact < 0.0f || pred.TimeToImpact > 15.0f || std::isnan(pred.TimeToImpact))
        return false;

    float maxPredictionDistance = 500.0f;
    float predictionDistance = ship.Location.Distance(pred.HullPosition) / 100.0f;

    if (std::isnan(predictionDistance) || predictionDistance > maxPredictionDistance)
        return false;

    if (pred.IsRotating)
    {
        if (pred.TurnRadius < 10.0f || pred.TurnRadius > 500.0f || std::isnan(pred.TurnRadius))
            return false;
    }


    return true;
}

void SDK::BlacklistShip(uintptr_t shipAddress, float durationSeconds)
{
    using namespace std::chrono;
    auto banUntil = steady_clock::now() + seconds((int)durationSeconds);
    m_CannonCache.BlacklistedShips[shipAddress] = banUntil;
}

bool SDK::IsShipBlacklisted(uintptr_t shipAddress)
{
    using namespace std::chrono;

    auto it = m_CannonCache.BlacklistedShips.find(shipAddress);
    if (it == m_CannonCache.BlacklistedShips.end())
        return false;

    auto now = steady_clock::now();
    if (now > it->second)
    {
        m_CannonCache.BlacklistedShips.erase(it);
        return false;
    }

    return true;
}

void SDK::CleanupBlacklist()
{
    using namespace std::chrono;
    auto now = steady_clock::now();

    for (auto it = m_CannonCache.BlacklistedShips.begin();
        it != m_CannonCache.BlacklistedShips.end(); )
    {
        if (now > it->second)
        {
            it = m_CannonCache.BlacklistedShips.erase(it);
        }
        else
        {
            ++it;
        }
    }
}