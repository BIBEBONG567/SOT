#pragma once
#include <Windows.h>
#include <string>
#include <vector>
#include <cmath>
#include <chrono>    
#include <unordered_map>
#include <d3d9.h>
#include <DirectXMath.h>

#define M_PI 3.14159265358979323846

class FVector
{
public:
    float x, y, z;

    FVector() : x(0.f), y(0.f), z(0.f) {}
    FVector(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}

    inline float Dot(const FVector& v) const
    {
        return x * v.x + y * v.y + z * v.z;
    }

    inline float Distance(const FVector& v) const
    {
        return sqrtf(powf(v.x - x, 2.0f) + powf(v.y - y, 2.0f) + powf(v.z - z, 2.0f));
    }

    FVector operator-(const FVector& v) const { return FVector(x - v.x, y - v.y, z - v.z); }
    FVector operator+(const FVector& v) const { return FVector(x + v.x, y + v.y, z + v.z); }
    FVector operator*(float number) const { return FVector(x * number, y * number, z * number); }
    FVector operator/(float number) const { return FVector(x / number, y / number, z / number); }
};

class Vector2
{
public:
    float x, y;
    Vector2() : x(0.f), y(0.f) {}
    Vector2(float _x, float _y) : x(_x), y(_y) {}
};

struct FMinimalViewInfo
{
    FVector Location;
    FVector Rotation;
    char pad_18[0x10];
    float FOV;
};

struct FCameraCacheEntry
{
    float Timestamp;
    char pad_4[0xC];
    FMinimalViewInfo POV;
};

enum class EGameVersion : uint8_t
{
    Unknown = 0,
    Steam,
    Xbox
};

namespace GameVersion
{
    inline EGameVersion DetectedVersion = EGameVersion::Unknown;

    inline const char* GetVersionName()
    {
        switch (DetectedVersion)
        {
        case EGameVersion::Steam: return "Steam";
        case EGameVersion::Xbox:  return "Xbox";
        default:                  return "Unknown";
        }
    }
}

namespace Offsets
{
    // These are set at runtime by DetectGameVersion()
    inline uintptr_t GWorld = 0;
    inline uintptr_t GNames = 0;

    namespace Steam
    {
        inline constexpr uintptr_t GWorld = 0x93E7B10;
        inline constexpr uintptr_t GNames = 0x930B598;
    }

    namespace Xbox
    {
        inline constexpr uintptr_t GWorld = 0x8E22960;
        inline constexpr uintptr_t GNames = 0x8D45908;
    }

    // PLAYER 
    inline uintptr_t OwningGameInstance = 0x250;
    inline uintptr_t LocalPlayerArray = 0x38;
    inline uintptr_t PlayerController = 0x30;
    inline uintptr_t AcknowledgedPawn = 0x410;
    inline uintptr_t PlayerCameraManager = 0x430;
    inline uintptr_t CameraCachePrivate = 0x410;
    inline uintptr_t BoneArray = 0x5C8;
    inline uintptr_t ComponentToWorld = 0x140;
    inline uintptr_t DefaultFOV = 0x3b8;

    // ACTOR 
    inline uintptr_t RootComponent = 0x160;
    inline uintptr_t RelativeLocation = 0x11C;
    inline uintptr_t RelativeRotation = 0x104;
    inline uintptr_t ActorId = 0x24;
    inline uintptr_t SkeletalMesh = 0x418;
    inline uintptr_t PlayerState = 0x3C0;
    inline uintptr_t ControlRotation = 0x3D0;

    // LEVELS
    inline uintptr_t PersistentLevel = 0x60;
    inline uintptr_t OwningActor = 0xA0;
    inline uintptr_t ActorCluster = 0xC8;
    inline uintptr_t Actors = 0x28;

    // PLAYER HEALTH
    inline uintptr_t HealthComponent = 0x8A0; //AAthenaCharacter
    inline uintptr_t CurrentHealth = 0xD4; //UHealthComponent
    inline uintptr_t MaxHealth = 0xD0;
    inline uintptr_t PlayerName = 0x3A8; //APlayerState

    // SHIP DAMAGE
    inline uintptr_t HullDamage = 0xFB0;  // maybe 0x1118(0x08)
    inline uintptr_t InternalWater = 0x438;
    inline uintptr_t WaterAmount = 0x3F4; //AShipInternalWater
    inline uintptr_t InternalWaterParams = 0x3B8; //AShipInternalWater
    inline uintptr_t MaxWaterAmount = 0x8;
    inline uintptr_t ActiveHullDamageZones = 0x450; //AHullDamage
    inline uintptr_t DamageLevel = 0x754;
    inline uintptr_t DamageZoneSceneRoot = 0x0450; //ADamageZone
    inline uintptr_t DamageZoneHoleDecal = 0x05B0; //HoleDecalComponent
    inline uintptr_t DamageZoneDamageLevel = 0x0754; //ADamageZone -> DamageLevel

    // Walk underwater

    inline uintptr_t SwimParams = 0x0590; // UAthenaCharacterMovementComponent -> SwimParams
    inline uintptr_t ExitSwimmingDepth = 0x0004;
    inline uintptr_t EnterSwimmingDepth = 0x0000;
    inline uintptr_t CharacterMovement = 0x0708;

    // ANTI AFK
    inline uintptr_t IdleDisconnectEnabled = 0x1A71; // AOnlineAthenaPlayerController

    // SCENE COMPONENT
    inline uintptr_t SceneComponentRelativeLocation = 0xF8;

    // CREW SYSTEM - NUEVOS OFFSETS
    inline uintptr_t GameState = 0x0040;              // UWorld -> GameState
    inline uintptr_t CrewService = 0x05D0;            // AthenaGameState -> CrewService
    inline uintptr_t Crews = 0x0478;                  // ACrewService -> TArray<FCrew>
    inline uintptr_t FCrew_Size = 0xA0;               // Tamaño de FCrew (160 bytes)
    inline uintptr_t FCrew_Players = 0x20;            // FCrew -> TArray<APlayerState*>
    inline uintptr_t APlayerState_PlayerId = 0x03C8;  // APlayerState -> PlayerId (int32)

    // WEAPON SYSTEM
    namespace AProjectileWeapon
    {
        inline uintptr_t WeaponParameters = 0x848;  // AProjectileWeapon -> WeaponParameters
        inline uintptr_t CurrentWeapon = 0x458;     // AAthenaCharacter -> CurrentWeapon
    }

    // AIR CONTROL SYSTEM 
    namespace AirControl
    {
        // APawn offsets
        inline uintptr_t ControlInputVector = 0x03F8;      // FVector - Input del jugador
        inline uintptr_t LastControlInputVector = 0x0404;  // FVector - Último input

        // AController offsets  
        inline uintptr_t ControlRotation = 0x03D0;         // FRotator - Rotación de control

        // UCharacterMovementComponent offsets
        inline uintptr_t MovementMode = 0x0188;            // uint8 - EMovementMode

        // AAthenaCharacter offsets
        inline uintptr_t AthenaCharacterMovementComponent = 0x0708;  // UAthenaCharacterMovementComponent*
    }

    // CANNON/HARPOON FOV
    namespace CannonHarpoon
    {
        // AAthenaPlayerState offsets
        inline uintptr_t PlayerActivityComponent = 0x0468;  // UPlayerActivityComponent*

        // UPlayerActivityComponent offsets
        inline uintptr_t TopPriorityActivity = 0x00C0;      // uint8_t (EPlayerActivityType)
    }

    namespace WeaponParameters
    {
        inline uintptr_t IntoAimingDuration = 0x010;      // Tiempo para entrar en modo apuntar
        inline uintptr_t RecoilDuration = 0x014;          // Tiempo de recarga
        inline uintptr_t EquipDuration = 0x00C;           // Tiempo de equipar arma
        inline uintptr_t SecondsUntilZoomStarts = 0x178;  // Tiempo hasta iniciar zoom
    }

   // CANNON PREDICTION SYSTEM
    namespace CannonPrediction
    {
        // AShip -> ShipMovementProxyComponent (UChildActorComponent*)
        inline uintptr_t ShipMovementProxyComponent = 0x0638;

        // UChildActorComponent -> ChildActor (AActor*)
        inline uintptr_t ChildActor = 0x02D8;

        // FRepMovement en el ProxyActor
        // El FRepMovement NO está en 0x90, está en 0x3B0 en el proxy actor
        inline uintptr_t ProxyReplicatedMovement = 0x03B0;

        // FRepMovement internal offsets
        inline uintptr_t LinearVelocity = 0x0000;   // FVector (12 bytes)
        inline uintptr_t AngularVelocity = 0x000C;  // FVector (12 bytes)
        inline uintptr_t RepLocation = 0x0018;      // FVector (12 bytes)
        inline uintptr_t RepRotation = 0x0024;      // FRotator (12 bytes)

        // Cannon projectile parameters
        inline float ProjectileSpeed = 5700.0f;
        inline float GravityScale = 0.712f;
        inline float Gravity = 981.0f;  // cm/s²
    }

    // AIM PREDICTION
    namespace AimPrediction
    {
        // UMovementComponent offsets
        inline uintptr_t Velocity = 0x00CC;  // FVector - Velocidad del jugador

        // Ruta para velocidad de proyectil del arma
        // AProjectileWeapon -> WeaponParameters -> AmmoParams -> Velocity
        inline uintptr_t WeaponParameters = 0x0848;     // FProjectileWeaponParameters
        inline uintptr_t AmmoParams = 0x0080;           // FWeaponProjectileParams (dentro de WeaponParameters)
        inline uintptr_t ProjectileVelocity = 0x0010;   // float (dentro de AmmoParams)

        // Offset directo desde arma: 0x0848 + 0x0080 + 0x0010 = 0x08D8
        inline uintptr_t ProjectileVelocityDirect = 0x08D8;

        // Velocidad de bala bajo agua (multiplicador o valor fijo)
        // Las balas son ~10x más lentas bajo agua
        inline float UnderwaterSpeedMultiplier = 0.1f;

        // Velocidad de respaldo si no podemos leer del arma
        inline float FallbackBulletSpeed = 30000.0f;

        // Distancia mínima para activar predicción (en metros)
        inline float MinPredictionDistanceLand = 0.0f;
        inline float MinPredictionDistanceWater = 0.0f;
    }

    // FOG SYSTEM - LIGHTING CONTROLLER
    namespace LightingController
    {
        // Offsets de ALightingController
        inline uintptr_t Fog = 0x0778;                    // UExponentialHeightFogComponent*
        inline uintptr_t UnderwaterFog = 0x0780;          // UExponentialHeightFogComponent*

        // Offsets dentro de UExponentialHeightFogComponent
        inline uintptr_t FogDensity = 0x02D0;
        inline uintptr_t FogMaxOpacity = 0x0318;
        inline uintptr_t StartDistance = 0x031C;
        inline uintptr_t FogHeightFalloff = 0x0314;
        inline uintptr_t FogInscatteringColor = 0x02D4;   // FLinearColor (16 bytes)

        // Offsets principales del actor BP_LightingController_C
        inline uintptr_t FixedTimeOfDay = 0x06F8;          // float - Hora fija del día
        inline uintptr_t FixedDay = 0x06FC;                // int - Día fijo
        inline uintptr_t IsFixedTimeOfDay = 0x0700;        // bool - Activar tiempo fijo

        // Componentes de iluminación
        inline uintptr_t DirectionalLight = 0x0760;        // UDirectionalLightComponent* - Luz del sol
        inline uintptr_t SkyLight = 0x07A0;                // USkyLightComponent* - Luz del cielo
        inline uintptr_t GlobalPostProcess = 0x0788;       // UPostProcessComponent* - Post process

        // Offsets dentro de UDirectionalLightComponent
        namespace DirectionalLightComponent
        {
            inline uintptr_t Intensity = 0x0248;           // float - Intensidad de luz
            inline uintptr_t LightColor = 0x0244;          // FLinearColor - Color de luz
        }

        // Offsets dentro de USkyLightComponent
        namespace SkyLightComponent
        {
            inline uintptr_t Intensity = 0x0248;           // float - Intensidad
        }

        // Offsets dentro de UPostProcessComponent
        namespace PostProcessComponent
        {
            inline uintptr_t Settings = 0x0230;            // FPostProcessSettings
        }

        // Offsets dentro de FPostProcessSettings
        namespace PostProcessSettings
        {
            inline uintptr_t AutoExposureBias = 0x0004;    // float - Control de brillo
            inline uintptr_t AutoExposureMinBrightness = 0x0008;  // float
            inline uintptr_t AutoExposureMaxBrightness = 0x000C;  // float
        }
    }
}

// CANNON PREDICTION RENDER DATA
struct CannonTargetPoint
{
    FVector WorldPosition;
    Vector2 ScreenPosition;
    float ColorR, ColorG, ColorB, ColorA;  //usar floats en vez de ImColor
    bool IsVisible;
    std::string Label;
    float Distance;

    CannonTargetPoint()
    {
        IsVisible = false;
        Distance = 0.0f;
        ColorR = ColorG = ColorB = ColorA = 1.0f;  // Blanco por defecto
    }

    // Helper para crear el color fácilmente
    void SetColor(float r, float g, float b, float a = 1.0f)
    {
        ColorR = r;
        ColorG = g;
        ColorB = b;
        ColorA = a;
    }
};
struct CrewMember
{
    uint64_t PlayerId;
    std::string PlayerName;
};

// PLAYER ACTIVITY ENUM 
enum class EPlayerActivityType : uint8_t
{
    None = 0,
    Bailing = 1,
    Cannon = 2,
    Cannon_END = 3,
    Capstan = 4,
    Capstan_END = 5,
    CarryingBooty = 6,
    CarryingBooty_END = 7,
    Combat = 8,
    Combat_END = 9,
    Dead = 10,
    Dead_END = 11,
    Digging = 12,
    Dousing = 13,
    EmptyingBucket = 14,
    Harpoon = 15,
    Harpoon_END = 16,
    LoseHealth = 17,
    Repairing = 18,
    Sails = 19,
    Sails_END = 20,
    UndoingRepair = 21,
    Wheel = 22,
    Wheel_END = 23,
    RemovingSpear = 24,
    MAX = 25
};

// TARGET HISTORY FOR SILENT AIM VELOCITY PREDICTION
struct TargetHistory
{
    FVector lastPos;
    FVector velocity;
    std::chrono::high_resolution_clock::time_point lastSeenTime;
    bool initialized;

    TargetHistory()
        : lastPos(0, 0, 0)
        , velocity(0, 0, 0)
        , initialized(false)
    {
    }
};

namespace Cache
{
    inline uintptr_t GWorld = 0;
    inline uintptr_t GNames = 0;
    inline uintptr_t LocalPlayer = 0;
    inline uintptr_t PlayerController = 0;
    inline uintptr_t AcknowledgedPawn = 0;
    inline uintptr_t RootComponent = 0;
    inline uintptr_t CameraManager = 0;
    inline FVector CameraLocation;
    inline FVector CameraRotation;
    inline FVector LocalPlayerLocation;
    inline FCameraCacheEntry CameraCache;
    inline int ScreenWidth = 1920;
    inline int ScreenHeight = 1080;

    inline uint64_t LocalPlayerId = 0;
    inline std::vector<CrewMember> CrewMembers;
    inline bool IsInCrew = false;

    // CANNON PREDICTION
    inline uintptr_t OwnShip = 0;
    inline bool IsUsingCannon = false;
    inline std::vector<CannonTargetPoint> CannonPredictionPoints;
}

namespace BoneIndex
{
    // BONE INDICES (U need to find the new index, is outdate)

    // Cabeza y cuello
    inline int Head = 11;          // Cabeza (quijada superior)
    inline int Jaw = 10;           // Quijada inferior
    inline int Neck1 = 9;          // Garganta superior
    inline int Neck2 = 8;          // Garganta media
    inline int Neck3 = 7;          // Garganta inferior (conecta con hombros)

    // Brazos - DERECHO
    inline int RightShoulder = 81; // Hombro derecho
    inline int RightElbow = 82;    // Codo derecho
    inline int RightHand = 83;     // Mano derecha

    // Brazos - IZQUIERDO
    inline int LeftShoulder = 52;  // Hombro izquierdo
    inline int LeftElbow = 53;     // Codo izquierdo
    inline int LeftHand = 54;      // Mano izquierda

    // Columna vertebral
    inline int Spine1 = 6;         // Columna superior
    inline int Spine2 = 5;         // Columna media
    inline int Pelvis = 2;         // Cadera/Pelvis (centro)

    // Piernas - DERECHA
    inline int RightHip = 115;     // Cadera derecha
    inline int RightKnee = 112;    // Rodilla derecha
    inline int RightFoot = 113;    // Pie derecho

    // Piernas - IZQUIERDA
    inline int LeftHip = 110;      // Cadera izquierda
    inline int LeftKnee = 107;     // Rodilla izquierda
    inline int LeftFoot = 108;     // Pie izquierdo
}

// TRANSFORM STRUCTURE
struct FQuat
{
    float x, y, z, w;
};

struct FTransform
{
    FQuat rot;
    FVector translation;
    char pad[4];
    FVector scale;
    char pad1[4];

    D3DMATRIX ToMatrixWithScale()
    {
        D3DMATRIX m;
        m._41 = translation.x;
        m._42 = translation.y;
        m._43 = translation.z;

        float x2 = rot.x + rot.x;
        float y2 = rot.y + rot.y;
        float z2 = rot.z + rot.z;

        float xx2 = rot.x * x2;
        float yy2 = rot.y * y2;
        float zz2 = rot.z * z2;
        m._11 = (1.0f - (yy2 + zz2)) * scale.x;
        m._22 = (1.0f - (xx2 + zz2)) * scale.y;
        m._33 = (1.0f - (xx2 + yy2)) * scale.z;

        float yz2 = rot.y * z2;
        float wx2 = rot.w * x2;
        m._32 = (yz2 - wx2) * scale.z;
        m._23 = (yz2 + wx2) * scale.y;

        float xy2 = rot.x * y2;
        float wz2 = rot.w * z2;
        m._21 = (xy2 - wz2) * scale.y;
        m._12 = (xy2 + wz2) * scale.x;

        float xz2 = rot.x * z2;
        float wy2 = rot.w * y2;
        m._31 = (xz2 + wy2) * scale.z;
        m._13 = (xz2 - wy2) * scale.x;

        m._14 = 0.0f;
        m._24 = 0.0f;
        m._34 = 0.0f;
        m._44 = 1.0f;

        return m;
    }
};

inline D3DMATRIX MatrixMultiplication(D3DMATRIX pM1, D3DMATRIX pM2)
{
    D3DMATRIX pOut;
    pOut._11 = pM1._11 * pM2._11 + pM1._12 * pM2._21 + pM1._13 * pM2._31 + pM1._14 * pM2._41;
    pOut._12 = pM1._11 * pM2._12 + pM1._12 * pM2._22 + pM1._13 * pM2._32 + pM1._14 * pM2._42;
    pOut._13 = pM1._11 * pM2._13 + pM1._12 * pM2._23 + pM1._13 * pM2._33 + pM1._14 * pM2._43;
    pOut._14 = pM1._11 * pM2._14 + pM1._12 * pM2._24 + pM1._13 * pM2._34 + pM1._14 * pM2._44;
    pOut._21 = pM1._21 * pM2._11 + pM1._22 * pM2._21 + pM1._23 * pM2._31 + pM1._24 * pM2._41;
    pOut._22 = pM1._21 * pM2._12 + pM1._22 * pM2._22 + pM1._23 * pM2._32 + pM1._24 * pM2._42;
    pOut._23 = pM1._21 * pM2._13 + pM1._22 * pM2._23 + pM1._23 * pM2._33 + pM1._24 * pM2._43;
    pOut._24 = pM1._21 * pM2._14 + pM1._22 * pM2._24 + pM1._23 * pM2._34 + pM1._24 * pM2._44;
    pOut._31 = pM1._31 * pM2._11 + pM1._32 * pM2._21 + pM1._33 * pM2._31 + pM1._34 * pM2._41;
    pOut._32 = pM1._31 * pM2._12 + pM1._32 * pM2._22 + pM1._33 * pM2._32 + pM1._34 * pM2._42;
    pOut._33 = pM1._31 * pM2._13 + pM1._32 * pM2._23 + pM1._33 * pM2._33 + pM1._34 * pM2._43;
    pOut._34 = pM1._31 * pM2._14 + pM1._32 * pM2._24 + pM1._33 * pM2._34 + pM1._34 * pM2._44;
    pOut._41 = pM1._41 * pM2._11 + pM1._42 * pM2._21 + pM1._43 * pM2._31 + pM1._44 * pM2._41;
    pOut._42 = pM1._41 * pM2._12 + pM1._42 * pM2._22 + pM1._43 * pM2._32 + pM1._44 * pM2._42;
    pOut._43 = pM1._41 * pM2._13 + pM1._42 * pM2._23 + pM1._43 * pM2._33 + pM1._44 * pM2._43;
    pOut._44 = pM1._41 * pM2._14 + pM1._42 * pM2._24 + pM1._43 * pM2._34 + pM1._44 * pM2._44;

    return pOut;
}

struct HostileData
{
    uintptr_t Address;
    uintptr_t Mesh;
    std::string Name;          // Nombre para mostrar (ej: "Skeleton", "Megalodon")
    std::string RawName;       // Nombre interno del actor
    FVector Location;
    float Distance;
    float Health;
    float MaxHealth;
};

struct CannonTargetData
{
    uintptr_t ShipAddress;

    // Velocidades
    FVector LinearVelocity;
    FVector AngularVelocity;

    // Puntos de impacto (mundo)
    FVector MastPosition;      // Mástil
    FVector HullPosition;      // Centro/casco
    std::vector<FVector> HolePositions;  // Agujeros existentes

    // Predicciones calculadas
    FVector PredictedMast;
    FVector PredictedHull;
    std::vector<FVector> PredictedHoles;

    float Distance;
    bool IsValid;
};

struct ShipVelocityData
{
    FVector LinearVelocity;   // Velocidad lineal (cm/s)
    FVector AngularVelocity;  // Velocidad angular (rad/s o deg/s)
    FVector Rotation;         // Rotación actual (Pitch, Yaw, Roll)
    FVector Location;         // Ubicación actual
    bool IsValid;

    ShipVelocityData() : LinearVelocity(0, 0, 0), AngularVelocity(0, 0, 0),
        Rotation(0, 0, 0), Location(0, 0, 0), IsValid(false) {
    }

    // Obtener velocidad en m/s (magnitud horizontal)
    float GetSpeedMS() const {
        return sqrtf(LinearVelocity.x * LinearVelocity.x +
            LinearVelocity.y * LinearVelocity.y) / 100.0f;
    }

    // Obtener heading (dirección de movimiento) en radianes
    float GetHeadingRadians() const {
        return atan2f(LinearVelocity.y, LinearVelocity.x);
    }

    // Obtener yaw del barco en radianes
    float GetYawRadians() const {
        return Rotation.y * (M_PI / 180.0f);
    }

    // Determinar si está girando a la izquierda (true) o derecha (false)
    bool IsTurningLeft() const {
        return AngularVelocity.z > 0.0f;
    }
};

struct FRepMovement
{
    FVector LinearVelocity;      // 0x0000
    FVector AngularVelocity;     // 0x000C
    FVector Location;            // 0x0018
    FVector Rotation;            // 0x0024 (FRotator pero usamos FVector, mismo tamaño)
    uint8_t Flags;               // 0x0030
    uint8_t LocationQuantization;// 0x0031
    uint8_t VelocityQuantization;// 0x0032
    uint8_t RotationQuantization;// 0x0033
    uint8_t Padding[4];          // 0x0034
};

namespace HostileDefinitions
{
    struct HostileInfo
    {
        std::string DisplayName;
        bool IsAggressive;  // true = enemigo activo, false = neutral
    };

    inline std::unordered_map<std::string, HostileInfo> Hostiles = {
        // Skeletons
        {"BP_SkeletonPawnBase_C", {"Skeleton", true}},
        {"BP_Skeleton_Pistol_C", {"Skeleton (Pistol)", true}},
        {"BP_Skeleton_Blunderbuss_C", {"Skeleton (Blunderbuss)", true}},
        {"BP_Skeleton_EyeOfReach_C", {"Skeleton (Sniper)", true}},
        {"BP_Skeleton_Cutlass_C", {"Skeleton (Sword)", true}},

        // Phantom Skeletons
        {"BP_PhantomPawnBase_C", {"Phantom", true}},
        {"BP_Phantom_Pistol_C", {"Phantom (Pistol)", true}},
        {"BP_Phantom_Blunderbuss_C", {"Phantom (Blunderbuss)", true}},
        {"BP_Phantom_EyeOfReach_C", {"Phantom (Sniper)", true}},
        {"BP_Phantom_Cutlass_C", {"Phantom (Sword)", true}},

        // Ocean Crawlers
        {"BP_OceanCrawlerCharacter_Hermit_C", {"Hermit", true}},
        {"BP_OceanCrawlerCharacter_Eelectric_C", {"Eel-ectric", true}},
        {"BP_OceanCrawlerCharacter_Crab_C", {"Crab", true}},

        // Sirens
        {"BP_SirenGruntPawn_C", {"Siren", true}},
        {"BP_SirenLeaderPawn_C", {"Siren Leader", true}},

        // Sea Creatures
        {"BP_Shark_C", {"Shark", true}},
        {"BP_TinyShark_C", {"Megalodon", true}},
        {"BP_Kraken_C", {"Kraken", true}},

        // Ashen Lords / Bosses
        {"BP_GiantSkeletonPawnBase_C", {"Ashen Lord", true}},
        {"BP_AshenLordBoss_C", {"Ashen Lord Boss", true}},

        // Captain Skeletons
        {"BP_SkeletonCaptain_C", {"Skeleton Captain", true}},
        {"BP_SkeletonLord_C", {"Skeleton Lord", true}},

        // Ghost Ships NPCs
        {"BP_GhostPawn_C", {"Ghost", true}},

        // Mermaid (neutral - for loot retrieval)
        {"BP_Mermaid_C", {"Mermaid", false}},
        {"BP_LootStorage_Retrieve_C", {"Loot Mermaid", false}},
    };

    inline bool GetHostileInfo(const std::string& rawName, HostileInfo& outInfo)
    {
        // Búsqueda exacta
        auto it = Hostiles.find(rawName);
        if (it != Hostiles.end())
        {
            outInfo = it->second;
            return true;
        }

        // Búsqueda parcial para variantes
        for (const auto& pair : Hostiles)
        {
            if (rawName.find(pair.first.substr(0, pair.first.length() - 2)) != std::string::npos)
            {
                outInfo = pair.second;
                return true;
            }
        }

        return false;
    }
}

inline std::vector<HostileData> HostileList;

struct HoleZoneData
{
    FVector Location;
    int DamageLevel;
};

struct ShipData
{
    uintptr_t Address;
    std::string Name;
    FVector Location;
    float Distance;
    int HoleCount;
    float WaterPercent;

    std::vector<HoleZoneData> HoleZones;
};

struct PlayerData
{
    uintptr_t Address;
    uintptr_t Mesh;
    uintptr_t State;
    std::string Name;
    FVector Location;
    float Distance;
    float Health;
    float MaxHealth;
    bool IsCrewmate = false;
};

struct ItemData
{
    uintptr_t Address;
    std::string Name;          // Nombre para mostrar (ej: "Captain's Chest")
    std::string RawName;       // Nombre interno del actor
    FVector Location;
    float Distance;
    int Rarity;                // 0=Common, 1=Rare, 2=Legendary, 3=Mythical, 4=Special
};

// ITEM DEFINITIONS
// Mapeo:  RawName -> {DisplayName, Rarity}
namespace ItemDefinitions
{
    struct ItemInfo
    {
        std::string DisplayName;
        int Rarity; // 0=Common, 1=Rare, 2=Legendary, 3=Mythical, 4=Special
    };

    inline std::unordered_map<std::string, ItemInfo> Items = {
        // ----- CHESTS -----
        // Mythical/Special Chests
        {"BP_TreasureChest_ItemInfo_Fort_C", {"Stronghold Chest", 4}},
        {"BP_TreasureChest_Vault_ItemInfo_C", {"Chest of Ancient Tributes", 4}},
        {"BP_TreasureChest_ItemInfo_Ghost_C", {"Chest of the Damned", 4}},
        {"BP_TreasureChest_ItemInfo_Drunken_C", {"Chest of a Thousand Grogs", 4}},
        {"BP_TreasureChest_ItemInfo_ChestOfRage_C", {"Chest of Rage", 4}},
        {"BP_TreasureChest_ItemInfo_Weeping_C", {"Chest of Sorrow", 4}},
        {"BP_TreasureChest_ItemInfo_EverlastingSorrow_C", {"Chest of Everlasting Sorrow", 4}},

        // Captain's Chest (Mythical)
        {"BP_TreasureChest_ItemInfo_Mythical_C", {"Captain's Chest", 3}},
        {"BP_TreasureChest_Vault_Mythical_ItemInfo_C", {"Captain's Chest (Vault)", 3}},
        {"BP_TreasureChest_ItemInfo_Mythical_DVR_C", {"Ashen Captain's Chest", 3}},
        {"BP_ShipwreckTreasureChest_ItemInfo_Mythical_C", {"Shipwrecked Captain's Chest", 3}},
        {"BP_SK_CoralChest_ItemInfo_Mythical_C", {"Coral Captain's Chest", 3}},
        {"BP_TreasureChest_ItemInfo_AIShip_C", {"Skeleton Captain's Chest", 3}},

        // Marauder's Chest (Legendary)
        {"BP_TreasureChest_ItemInfo_Legendary_C", {"Marauder's Chest", 2}},
        {"BP_TreasureChest_Vault_Legendary_ItemInfo_C", {"Marauder's Chest (Vault)", 2}},
        {"BP_TreasureChest_ItemInfo_Legendary_DVR_C", {"Ashen Marauder's Chest", 2}},
        {"BP_ShipwreckTreasureChest_ItemInfo_Legendary_C", {"Shipwrecked Marauder's Chest", 2}},
        {"BP_SK_CoralChest_ItemInfo_Legendary_C", {"Coral Marauder's Chest", 2}},

        // Seafarer's Chest (Rare)
        {"BP_TreasureChest_ItemInfo_Rare_C", {"Seafarer's Chest", 1}},
        {"BP_TreasureChest_Vault_Rare_ItemInfo_C", {"Seafarer's Chest (Vault)", 1}},
        {"BP_TreasureChest_ItemInfo_Rare_DVR_C", {"Ashen Seafarer's Chest", 1}},
        {"BP_ShipwreckTreasureChest_ItemInfo_Rare_C", {"Shipwrecked Seafarer's Chest", 1}},
        {"BP_SK_CoralChest_ItemInfo_Rare_C", {"Coral Seafarer's Chest", 1}},

        // Castaway's Chest (Common)
        {"BP_TreasureChest_ItemInfo_Common_C", {"Castaway's Chest", 0}},
        {"BP_TreasureChest_Vault_Common_ItemInfo_C", {"Castaway's Chest (Vault)", 0}},
        {"BP_TreasureChest_ItemInfo_Common_DVR_C", {"Ashen Castaway's Chest", 0}},
        {"BP_ShipwreckTreasureChest_ItemInfo_Common_C", {"Shipwrecked Castaway's Chest", 0}},
        {"BP_SK_CoralChest_ItemInfo_Common_C", {"Coral Castaway's Chest", 0}},

        // ---- SKULLS ----
        {"BP_BountyRewardSkull_ItemInfo_Fort_C", {"Stronghold Skull", 4}},
        {"BP_BountyRewardSkull_ItemInfo_Ghost_C", {"Skull of the Damned", 4}},
        {"BP_SkullAshenWindsItemInfo_C", {"Ashen Winds Skull", 4}},
        {"BP_BountyRewardSkull_ItemInfo_Mythical_C", {"Villainous Skull", 3}},
        {"BP_BountyRewardSkull_ItemInfo_Legendary_C", {"Hateful Skull", 2}},
        {"BP_BountyRewardSkull_ItemInfo_Rare_C", {"Disgraced Skull", 1}},
        {"BP_BountyRewardSkull_ItemInfo_Common_C", {"Foul Skull", 0}},

        // ---- ARTIFACTS ----
        {"BP_TreasureArtifact_ItemInfo_DVR_Mythical_C", {"Magma Grail", 3}},
        {"BP_TreasureArtifact_ItemInfo_DVR_Legendary_C", {"Devil's Remnant", 2}},
        {"BP_TreasureArtifact_ItemInfo_DVR_Rare_C", {"Brimstone Casket", 1}},
        {"BP_TreasureArtifact_ItemInfo_DVR_Common_C", {"Roaring Goblet", 0}},
        {"BP_TreasureArtifact_ItemInfo_impressive_01_a_C", {"Opulent Curio", 3}},
        {"BP_TreasureArtifact_ItemInfo_impressive_02_a_C", {"Adorned Receptacle", 3}},
        {"BP_TreasureArtifact_ItemInfo_impressive_03_a_C", {"Peculiar Relic", 3}},
        {"BP_TreasureArtifact_ItemInfo_goblet_03_a_C", {"Gilded Chalice", 2}},
        {"BP_TreasureArtifact_ItemInfo_vase_03_a_C", {"Ornate Carafe", 2}},
        {"BP_TreasureArtifact_ItemInfo_box_03_a_C", {"Golden Reliquary", 2}},
        {"BP_TreasureArtifact_ItemInfo_goblet_02_a_C", {"Silvered Cup", 1}},
        {"BP_TreasureArtifact_ItemInfo_vase_02_a_C", {"Elaborate Flagon", 1}},
        {"BP_TreasureArtifact_ItemInfo_box_02_a_C", {"Decorative Coffer", 1}},
        {"BP_TreasureArtifact_ItemInfo_goblet_01_a_C", {"Ancient Goblet", 0}},
        {"BP_TreasureArtifact_ItemInfo_vase_01_a_C", {"Mysterious Vessel", 0}},
        {"BP_TreasureArtifact_ItemInfo_box_01_a_C", {"Bronze Secret-Keeper", 0}},

        // GUNPOWDER 
        {"BP_MerchantCrate_BigGunpowderBarrel_ItemInfo_C", {"Stronghold Gunpowder", 4}},
        {"BP_MerchantCrate_GunpowderBarrel_ItemInfo_C", {"Gunpowder Barrel", 1}},
        {"BP_MerchantCrate_MegaGunpowderBarrel_ItemInfo_C", {"Mega Gunpowder Barrel", 4}},

        // MERCHANT CRATES
        {"BP_MerchantCrate_GhostResourceCrate_ItemInfo_C", {"Storage Crate of the Damned", 4}},
        {"BP_MerchantCrate_GhostCannonballCrate_ItemInfo_C", {"Cannonball Crate of the Damned", 4}},
        {"BP_MerchantCrate_Commodity_Fort_ItemInfo_C", {"Crate of Ancient Bone Dust", 4}},
        {"BP_MerchantCrate_Commodity_Gemstones_ItemInfo_C", {"Crate of Precious Gemstones", 3}},
        {"BP_MerchantCrate_Commodity_Minerals_ItemInfo_C", {"Crate of Minerals", 2}},
        {"BP_MerchantCrate_Commodity_SpiceCrate_ItemInfo_C", {"Crate of Exquisite Spices", 2}},
        {"BP_MerchantCrate_Commodity_SilkCrate_ItemInfo_C", {"Crate of Exotic Silks", 2}},
        {"BP_MerchantCrate_Commodity_TeaCrate_ItemInfo_C", {"Crate of Rare Tea", 1}},
        {"BP_MerchantCrate_Commodity_SugarCrate_ItemInfo_C", {"Crate of Fine Sugar", 1}},
        {"BP_MerchantCrate_Commodity_VolcanicStone_ItemInfo_C", {"Crate of Volcanic Stone", 2}},
        {"BP_MerchantCrate_Commodity_Ore_ItemInfo_C", {"Crate of Fine Ore", 1}},

        // ANIMALS
        {"BP_MerchantCrate_SnakeBasket_ItemInfo_C", {"Snake Basket", 1}},
        {"BP_MerchantCrate_ChickenCrate_C", {"Chicken Coop", 1}},
        {"BP_MerchantCrate_PigCrate_ItemInfo_C", {"Pig Crate", 1}},

        // CARGO
        {"BP_CargoRunCrate_Cloth_ItemInfo_C", {"Crate of Luxurious Cloth", 2}},
        {"BP_CargoRunCrate_Plants_ItemInfo_C", {"Crate of Plants", 2}},
        {"BP_CargoRunCrate_Rum_ItemInfo_C", {"Crate of Rum", 2}},

        // EMISSARY FLAGS
        {"BP_EmissaryFlotsam_Reapers_Rank5_ItemInfo_C", {"Reaper's Flag Lvl5", 4}},
        {"BP_EmissaryFlotsam_Reapers_Rank4_ItemInfo_C", {"Reaper's Flag Lvl4", 3}},
        {"BP_EmissaryFlotsam_Reapers_Rank3_ItemInfo_C", {"Reaper's Flag Lvl3", 2}},
        {"BP_EmissaryFlotsam_Reapers_Rank2_ItemInfo_C", {"Reaper's Flag Lvl2", 1}},
        {"BP_EmissaryFlotsam_Reapers_ItemInfo_C", {"Reaper's Flag Lvl1", 0}},
        {"BP_EmissaryFlotsam_AthenasFortune_Rank5_ItemInfo_C", {"Athena's Flag Lvl5", 4}},
        {"BP_EmissaryFlotsam_GoldHoarders_Rank5_ItemInfo_C", {"Gold Hoarder Flag Lvl5", 4}},
        {"BP_EmissaryFlotsam_OrderOfSouls_Rank5_ItemInfo_C", {"Order of Souls Flag Lvl5", 4}},
        {"BP_EmissaryFlotsam_MerchantAlliance_Rank5_ItemInfo_C", {"Merchant Flag Lvl5", 4}},

        // ATHENA 
        {"BP_LegendaryTreasureChest_ItemInfo_C", {"Chest of Legends", 4}},
        {"BP_LegendaryFortsmanChest_ItemInfo_C", {"Chest of Fortune", 4}},
        {"BP_TreasureArtifact_ItemInfo_Legendary_C", {"Chalice of Ancient Fortune", 4}},
        {"BP_BountyRewardSkull_ItemInfo_Legendary_Mythical_C", {"Skull of Ancient Fortune", 4}},

        // MERMAID GEMS
        {"BP_TreasureArtifact_ItemInfo_MermaidSapphire_C", {"Sapphire Mermaid Gem", 3}},
        {"BP_TreasureArtifact_ItemInfo_MermaidEmerald_C", {"Emerald Mermaid Gem", 2}},
        {"BP_TreasureArtifact_ItemInfo_MermaidRuby_C", {"Ruby Mermaid Gem", 1}},

        // AMMO/STORAGE
        {"BP_PortableAmmoCrate_ItemInfo_C", {"Ammo Chest", 1}},
        {"BP_MerchantCrate_WoodCrate_ItemInfo_C", {"Wood Crate", 0}},
        {"BP_MerchantCrate_CannonballCrate_ItemInfo_C", {"Cannonball Crate", 0}},
        {"BP_MerchantCrate_BananaCrate_ItemInfo_C", {"Fruit Crate", 0}},

        // RITUAL SKULLS
        {"BP_RitualSkull_ItemInfo_C", {"Ritual Skull", 4}},
        {"BP_FotDRitualSkull_ItemInfo_C", {"Reaper's Chest", 4}},

        // ASHES OF THE DAMNED
        {"BP_MerchantCrate_Commodity_GhostCrate_ItemInfo_C", {"Ashes of the Damned", 3}},

        // MANIFESTS
        {"BP_MerchantManifest_01d_ItemInfo_C", {"Revered Manifest", 3}},
        {"BP_MerchantManifest_01c_ItemInfo_C", {"Eminent Manifest", 2}},
        {"BP_MerchantManifest_01b_ItemInfo_C", {"Esteemed Manifest", 1}},
        {"BP_MerchantManifest_01a_ItemInfo_C", {"Prosperous Manifest", 0}},

        // TREASURE MAPS/MESSAGES
        {"BP_MessageInABottle_C", {"Message in a Bottle", 1}},
        {"BP_TatteredParchment_C", {"Tattered Parchment", 1}},
        { "BP_AshenChestCollectorsChest_ItemInfo_C", {"Ashen Collectors Chest", 3} },
        { "BP_AshenChestCollectorsChest_Unlocked_ItemInfo_C", {"Ashen Collectors Chest (Open)", 3} },
        { "BP_AshenKey_ItemInfo_C", {"Ashen Key", 1} },
        { "BP_AshenWindsSkull_ItemInfo_C", {"Ashen Winds Skull", 4} },
        { "BP_BountyRewardSkullItemInfo_AIShip_C", {"Skeleton Captain's Skull", 3} },
        { "BP_BountyRewardSkullItemInfo_Common_C", {"Foul Skull", 0} },
        { "BP_BountyRewardSkullItemInfo_Common_DVR_C", {"Ashen Foul Skull", 0} },
        { "BP_BountyRewardSkullItemInfo_Fort_C", {"Stronghold Skull", 4} },
        { "BP_BountyRewardSkullItemInfo_Ghost_Captain_C", {"Captain Skull of the Damned", 4} },
        { "BP_BountyRewardSkullItemInfo_Ghost_Common_C", {"Skull of the Damned", 4} },
        { "BP_BountyRewardSkullItemInfo_Legendary_C", {"Hateful Skull", 2} },
        { "BP_BountyRewardSkullItemInfo_Legendary_DVR_C", {"Ashen Hateful Skull", 2} },
        { "BP_BountyRewardSkullItemInfo_Mythical_C", {"Villainous Skull", 3} },
        { "BP_BountyRewardSkullItemInfo_Mythical_DVR_C", {"Ashen Villainous Skull", 3} },
        { "BP_BountyRewardSkullItemInfo_Rare_C", {"Disgraced Skull", 1} },
        { "BP_BountyRewardSkullItemInfo_Rare_DVR_C", {"Ashen Disgraced Skull", 1} },
        { "BP_BountyRewardSkull_PirateLegend_C", {"Skull of Ancient Fortune", 4} },
        { "BP_BountyRewardSkull_UncommonPirateLegend_C", {"Villainous Skull of Ancient Fortune", 4} },
        { "BP_CargoRunCrate_Cloth_ItemInfo_C", {"Crate of Luxurious Cloth", 2} },
        { "BP_CargoRunCrate_Plants_ItemInfo_C", {"Crate of Plants", 2} },
        { "BP_CargoRunCrate_Rum_ItemInfo_C", {"Crate of Rum", 2} },
        { "BP_CollectorsChest_ItemInfo_C", {"Collectors Chest", 2} },
        { "BP_FortReapersBounty_ItemInfo_C", {"Reaper's Bounty (Fort)", 4} },
        { "BP_FortReapersChest_ItemInfo_C", {"Reaper's Chest (Fort)", 4} },
        { "BP_FotD_StrongholdKey_ItemInfo_C", {"Fort of the Damned Key", 4} },
        { "BP_GoldPouches_ItemInfo_C", {"Gold Pouch", 0} },
        { "BP_GoldPouches_Phantom_ItemInfo_C", {"Phantom Gold Pouch", 1} },
        { "BP_LegendaryFort_StrongholdKey_ItemInfo_C", {"Fort of Fortune Key", 4} },
        { "BP_LockedEquipmentChest_ItemInfo_C", {"Old Sailor's Chest", 1} },
        { "BP_MA_CabinDoorKey_ItemInfo_C", {"Captain's Key", 3} },
        { "BP_MerchantCrate_AnyItemCrate_ItemInfo_C", {"Storage Crate", 1} },
        { "BP_MerchantCrate_BananaCrate_ItemInfo_C", {"Fruit Crate", 0} },
        { "BP_MerchantCrate_BigGunpowderBarrel_ItemInfo_C", {"Stronghold Gunpowder Barrel", 4} },
        { "BP_MerchantCrate_CannonballCrate_ItemInfo_C", {"Cannonball Crate", 0} },
        { "BP_MerchantCrate_ChickenCrate_C", {"Chicken Coop", 1} },
        { "BP_MerchantCrate_Commodity_Fort_ItemInfo_C", {"Crate of Ancient Bone Dust", 4} },
        { "BP_MerchantCrate_Commodity_Gemstones_ItemInfo_C", {"Crate of Precious Gemstones", 3} },
        { "BP_MerchantCrate_Commodity_GhostCrate_ItemInfo_C", {"Ashes of the Damned", 3} },
        { "BP_MerchantCrate_Commodity_Minerals_ItemInfo_C", {"Crate of Minerals", 2} },
        { "BP_MerchantCrate_Commodity_Ore_ItemInfo_C", {"Crate of Fine Ore", 1} },
        { "BP_MerchantCrate_Commodity_SilkCrate_ItemInfo_C", {"Crate of Exotic Silks", 2} },
        { "BP_MerchantCrate_Commodity_SpiceCrate_ItemInfo_C", {"Crate of Exquisite Spices", 2} },
        { "BP_MerchantCrate_Commodity_SugarCrate_ItemInfo_C", {"Crate of Fine Sugar", 1} },
        { "BP_MerchantCrate_Commodity_TeaCrate_ItemInfo_C", {"Crate of Rare Tea", 1} },
        { "BP_MerchantCrate_Commodity_VolcanicStone_ItemInfo_C", {"Crate of Volcanic Stone", 2} },
        { "BP_MerchantCrate_CommonPirateLegend_ItemInfo_C", {"Crate of Legendary Voyages", 3} },
        { "BP_MerchantCrate_FirebombCrate_ItemInfo_C", {"Firebomb Crate", 1} },
        { "BP_MerchantCrate_GhostCannonballCrate_ItemInfo_C", {"Cannonball Crate of the Damned", 4} },
        { "BP_MerchantCrate_GhostResourceCrate_ItemInfo_C", {"Storage Crate of the Damned", 4} },
        { "BP_MerchantCrate_GunpowderBarrel_ItemInfo_C", {"Gunpowder Barrel", 1} },
        { "BP_MerchantCrate_PigCrate_ItemInfo_C", {"Pig Crate", 1} },
        { "BP_MerchantCrate_PirateLegendBigGunpowderBarrel_ItemInfo_C", {"Keg of Ancient Black Powder", 4} },
        { "BP_MerchantCrate_SnakeBasket_ItemInfo_C", {"Snake Basket", 1} },
        { "BP_MerchantCrate_WoodCrate_ItemInfo_C", {"Wood Crate", 0} },
        { "BP_MerchantManifest_01a_ItemInfo_C", {"Prosperous Manifest", 0} },
        { "BP_MerchantManifest_01b_ItemInfo_C", {"Esteemed Manifest", 1} },
        { "BP_MerchantManifest_01c_ItemInfo_C", {"Eminent Manifest", 2} },
        { "BP_MerchantManifest_01d_ItemInfo_C", {"Revered Manifest", 3} },
        { "BP_MermaidGem_ItemInfo_Emerald_C", {"Emerald Mermaid Gem", 2} },
        { "BP_MermaidGem_ItemInfo_Ruby_C", {"Ruby Mermaid Gem", 1} },
        { "BP_MermaidGem_ItemInfo_Sapphire_C", {"Sapphire Mermaid Gem", 3} },
        { "BP_MessageInABottle_ItemInfo_C", {"Message in a Bottle", 0} },
        { "BP_OldKey_Goblet2_ItemInfo_C", {"Old Sailor's Key", 1} },
        { "BP_PL_StoneOfAncients_ItemInfo_C", {"Stone of Ancients", 4} },
        { "BP_PortableAmmoCrate_ItemInfo_C", {"Ammo Chest", 1} },
        { "BP_ReapersBounty_ItemInfo_C", {"Reaper's Bounty", 4} },
        { "BP_ReapersChest_ItemInfo_C", {"Reaper's Chest", 4} },
        { "BP_Ritual_Skull_ItemInfo_C", {"Ritual Skull", 4} },
        { "BP_SKLostCapSkullItemInfo_Common_C", {"Foul Coral Skull", 0} },
        { "BP_SKLostCapSkullItemInfo_Legendary_C", {"Hateful Coral Skull", 2} },
        { "BP_SKLostCapSkullItemInfo_Mythical_C", {"Villainous Coral Skull", 3} },
        { "BP_SKLostCapSkullItemInfo_Rare_C", {"Disgraced Coral Skull", 1} },
        { "BP_SK_CoralChest_ItemInfo_Common_C", {"Coral Castaway's Chest", 0} },
        { "BP_SK_CoralChest_ItemInfo_Legendary_C", {"Coral Marauder's Chest", 2} },
        { "BP_SK_CoralChest_ItemInfo_Mythical_C", {"Coral Captain's Chest", 3} },
        { "BP_SK_CoralChest_ItemInfo_Rare_C", {"Coral Seafarer's Chest", 1} },
        { "BP_SK_CoralCollectorsChest_ItemInfo_C", {"Coral Treasure Chest", 3} },
        { "BP_SK_SirenEssence_Emerald_ItemInfo_C", {"Emerald Breath of the Sea", 2} },
        { "BP_SK_SirenEssence_Ruby_ItemInfo_C", {"Ruby Breath of the Sea", 1} },
        { "BP_SK_SirenEssence_Sapphire_ItemInfo_C", {"Sapphire Breath of the Sea", 3} },
        { "BP_SeaFortGoldPouches_ItemInfo_C", {"Sea Fort Gold Pouch", 2} },
        { "BP_SeaFort_Key_StoreRoom_ItemInfo_C", {"Sea Fort Store Room Key", 2} },
        { "BP_SeaFort_Key_Vault_ItemInfo_C", {"Sea Fort Vault Key", 3} },
        { "BP_ShipwreckTreasureChest_ItemInfo_Common_C", {"Shipwrecked Castaway's Chest", 0} },
        { "BP_ShipwreckTreasureChest_ItemInfo_Legendary_C", {"Shipwrecked Marauder's Chest", 2} },
        { "BP_ShipwreckTreasureChest_ItemInfo_Mythical_C", {"Shipwrecked Captain's Chest", 3} },
        { "BP_ShipwreckTreasureChest_ItemInfo_Rare_C", {"Shipwrecked Seafarer's Chest", 1} },
        { "BP_SirenGem_ItemInfo_Emerald_C", {"Emerald Siren Gem", 2} },
        { "BP_SirenGem_ItemInfo_Ruby_C", {"Ruby Siren Gem", 1} },
        { "BP_SirenGem_ItemInfo_Sapphire_C", {"Sapphire Siren Gem", 3} },
        { "BP_SirenTrident_ItemInfo_C", {"Trident of Dark Tides", 3} },
        { "BP_SkeletonOrdersRiddle_ItemInfo_C", {"Skeleton Orders", 0} },
        { "BP_StrongholdKey_ItemInfo_C", {"Stronghold Key", 4} },
        { "BP_TreasureArtifact_ItemInfo_DVR_Common_C", {"Roaring Goblet", 0} },
        { "BP_TreasureArtifact_ItemInfo_DVR_Legendary_C", {"Devil's Remnant", 2} },
        { "BP_TreasureArtifact_ItemInfo_DVR_Mythical_C", {"Magma Grail", 3} },
        { "BP_TreasureArtifact_ItemInfo_DVR_Rare_C", {"Brimstone Casket", 1} },
        { "BP_TreasureArtifact_ItemInfo_box_01_a_C", {"Bronze Secret-Keeper", 0} },
        { "BP_TreasureArtifact_ItemInfo_box_02_a_C", {"Decorative Coffer", 1} },
        { "BP_TreasureArtifact_ItemInfo_box_03_a_C", {"Golden Reliquary", 2} },
        { "BP_TreasureArtifact_ItemInfo_goblet_01_a_C", {"Ancient Goblet", 0} },
        { "BP_TreasureArtifact_ItemInfo_goblet_02_a_C", {"Silvered Cup", 1} },
        { "BP_TreasureArtifact_ItemInfo_goblet_03_a_C", {"Gilded Chalice", 2} },
        { "BP_TreasureArtifact_ItemInfo_impressive_01_a_C", {"Opulent Curio", 3} },
        { "BP_TreasureArtifact_ItemInfo_impressive_02_a_C", {"Adorned Receptacle", 3} },
        { "BP_TreasureArtifact_ItemInfo_impressive_03_a_C", {"Peculiar Relic", 3} },
        { "BP_TreasureArtifact_ItemInfo_piratelegend_goblet_02_a_C", {"Chalice of Ancient Fortune", 4} },
        { "BP_TreasureArtifact_ItemInfo_piratelegendimpressive_03_a_C", {"Gilded Relic of Ancient Fortune", 4} },
        { "BP_TreasureArtifact_ItemInfo_vase_01_a_C", {"Mysterious Vessel", 0} },
        { "BP_TreasureArtifact_ItemInfo_vase_02_a_C", {"Elaborate Flagon", 1} },
        { "BP_TreasureArtifact_ItemInfo_vase_03_a_C", {"Ornate Carafe", 2} },
        { "BP_TreasureChest_ItemInfo_AIShip_C", {"Skeleton Captain's Chest", 4} },
        { "BP_TreasureChest_ItemInfo_ChestOfRage_C", {"Chest of Rage", 4} },
        { "BP_TreasureChest_ItemInfo_Common_C", {"Castaway's Chest", 0} },
        { "BP_TreasureChest_ItemInfo_Common_DVR_C", {"Ashen Castaway's Chest", 0} },
        { "BP_TreasureChest_ItemInfo_Drunken_C", {"Chest of a Thousand Grogs", 4} },
        { "BP_TreasureChest_ItemInfo_EverlastingSorrow_C", {"Chest of Everlasting Sorrow", 4} },
        { "BP_TreasureChest_ItemInfo_Fort_C", {"Stronghold Chest", 4} },
        { "BP_TreasureChest_ItemInfo_Ghost_C", {"Chest of the Damned", 4} },
        { "BP_TreasureChest_ItemInfo_Legendary_C", {"Marauder's Chest", 2} },
        { "BP_TreasureChest_ItemInfo_Legendary_DVR_C", {"Ashen Marauder's Chest", 2} },
        { "BP_TreasureChest_ItemInfo_Mythical_C", {"Captain's Chest", 3} },
        { "BP_TreasureChest_ItemInfo_Mythical_DVR_C", {"Ashen Captain's Chest", 3} },
        { "BP_TreasureChest_ItemInfo_PirateLegend_C", {"Chest of Legends", 4} },
        { "BP_TreasureChest_ItemInfo_PirateLegend_DVR_C", {"Ashen Chest of Legends", 4} },
        { "BP_TreasureChest_ItemInfo_Rare_C", {"Seafarer's Chest", 1} },
        { "BP_TreasureChest_ItemInfo_Rare_DVR_C", {"Ashen Seafarer's Chest", 1} },
        { "BP_TreasureChest_ItemInfo_Weeping_C", {"Chest of Sorrow", 4} },
        { "BP_TreasureChest_Vault_Common_ItemInfo_C", {"Castaway's Chest (Vault)", 0} },
        { "BP_TreasureChest_Vault_ItemInfo_C", {"Chest of Ancient Tributes", 4} },
        { "BP_TreasureChest_Vault_Legendary_ItemInfo_C", {"Marauder's Chest (Vault)", 2} },
        { "BP_TreasureChest_Vault_Mythical_ItemInfo_C", {"Captain's Chest (Vault)", 3} },
        { "BP_TreasureChest_Vault_Rare_ItemInfo_C", {"Seafarer's Chest (Vault)", 1} },
        { "BP_UnLockedEquipmentChest_ItemInfo_C", {"Old Sailor's Chest (Open)", 1} },
        { "BP_Wondrous_ItemInfo_C", {"Box of Wondrous Secrets", 4} },
        { "BP_trs_box_leg_01_a_ItemInfo_C", {"Offering of Legendary Goods", 4} },
        { "BP_trs_dark_shark_leg_01_a_ItemInfo_C", {"Artifact of Legendary Hunger", 4} },
        { "BP_trs_impressive_leg_01_a_ItemInfo_C", {"Athena's Relic", 4} },
        { "BP_trs_jar_leg_01_a_ItemInfo_C", {"Jar of Athena's Incense", 4} },
        { "BP_trs_jewellery_box_leg_01_a_ItemInfo_C", {"Legendary Fortune Keeper", 4} },
        { "BP_trs_leg_crain__leg_01_a_ItemInfo_C", {"Skull of Athena's Blessing", 4} }
    };

    // Funcion helper para obtener info de item
    inline bool GetItemInfo(const std::string& rawName, ItemInfo& outInfo)
    {
        auto it = Items.find(rawName);
        if (it != Items.end())
        {
            outInfo = it->second;
            return true;
        }
        return false;
    }
}

inline std::vector<ShipData> ShipList;
inline std::vector<PlayerData> PlayerList;
inline std::vector<ItemData> ItemList;