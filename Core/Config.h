#pragma once
#include <Windows.h>

namespace Config
{
    namespace ESP
    {
        inline bool MasterEnabled = true;

        namespace Ships
        {
            inline bool Enabled = true;
            inline bool ShowDistance = true;
            inline bool ShowName = true;
            inline bool ShowHealth = false;
            inline bool ShowHoles = true;
            inline bool wholesZone = true;
            inline bool ShowWaterLevel = true;
            inline float MaxDistance = 5000.0f;
            inline float Color[3] = { 1.0f, 0.0f, 0.0f };
        }

        namespace Players
        {
            inline bool Enabled = true;
            inline bool ShowBox = true;
            inline bool ShowName = true;
            inline bool ShowDistance = true;
            inline bool ShowHealth = true;
            inline bool ShowLines = false;
            inline bool ShowSkeleton = false;
            inline float SkeletonThickness = 1.5f;
            inline float SkeletonColor[3] = { 1.0f, 1.0f, 1.0f };
            inline float MaxDistance = 500.0f;
            inline float Color[3] = { 1.0f, 1.0f, 0.0f };
            inline float BoxColor[3] = { 0.0f, 1.0f, 0.0f };
            inline float TextColor[3] = { 1.0f, 1.0f, 1.0f };
            inline float LineColor[3] = { 1.0f, 1.0f, 0.0f };

            inline bool IgnoreTeammates = true;
        }

        namespace Items
        {
            inline bool Enabled = true;
            inline bool ShowDistance = true;
            inline bool ShowName = true;
            inline float MaxDistance = 300.0f;
            inline bool ShowCommon = false;
            inline bool ShowRare = true;
            inline bool ShowLegendary = true;
            inline bool ShowMythical = true;
            inline bool ShowSpecial = true;
            inline float CommonColor[3] = { 0.6f, 0.6f, 0.6f };
            inline float RareColor[3] = { 0.0f, 0.8f, 0.0f };
            inline float LegendaryColor[3] = { 0.0f, 0.5f, 1.0f };
            inline float MythicalColor[3] = { 0.8f, 0.0f, 0.8f };
            inline float SpecialColor[3] = { 1.0f, 0.8f, 0.0f };
        }

        namespace Hostiles
        {
            inline bool Enabled = true;
            inline bool ShowBox = true;
            inline bool ShowName = true;
            inline bool ShowDistance = true;
            inline bool ShowHealth = true;
            inline bool ShowLines = false;
            inline float MaxDistance = 300.0f;
            inline bool ShowSkeletons = true;
            inline bool ShowPhantoms = true;
            inline bool ShowOceanCrawlers = true;
            inline bool ShowSirens = true;
            inline bool ShowSharks = true;
            inline bool ShowMegalodon = true;
            inline bool ShowMermaids = false;
            inline float BoxColor[3] = { 1.0f, 0.5f, 0.0f };
            inline float TextColor[3] = { 1.0f, 0.6f, 0.2f };
            inline float LineColor[3] = { 1.0f, 0.4f, 0.0f };
            inline float HealthColor[3] = { 1.0f, 0.0f, 0.0f };
            inline bool ShowSkeleton = false;
            inline float SkeletonThickness = 1.5f;
            inline float SkeletonColor[3] = { 1.0f, 0.5f, 0.0f };
        }
    }

    namespace Aimbot
    {
        inline bool Enabled = false;
        inline bool DrawFOV = true;
        inline bool DrawAimLine = false;
        inline float FOV = 150.0f;
        inline float Smoothing = 6.0f;
        inline int AimKey = VK_RBUTTON;
        inline bool VisibleOnly = false;
        inline bool TargetPlayers = true;
        inline bool TargetSkeletons = false;
        inline int AimBone = 0;
        inline float MaxDistance = 500.0f;
        inline float FOVColor[3] = { 1.0f, 1.0f, 1.0f };
        inline float AimLineColor[3] = { 1.0f, 0.0f, 0.0f };

        inline bool IgnoreTeammates = true;
    }

    namespace SilentAim
    {
        inline bool Enabled = false;
        inline float FOV = 150.0f;                    
        inline bool DrawFOV = true;                    
        inline float FOVColor[3] = { 1.0f, 0.5f, 0.0f };
        inline bool TargetPlayers = true;
        inline bool TargetSkeletons = false;
        inline bool TargetTeammates = false;            
        inline bool TargetEnemies = true;               
        inline float MaxDistance = 500.0f;
        inline bool SilentAimAnyAngle = false;
        inline int ActivationKey = VK_RBUTTON;        
        inline bool UsePrediction = true;               
        inline float PredictionSmoothing = 0.15f;    
    }

    namespace Misc
    {
        inline bool NoRecoil = false;
        inline bool NoSpread = false;
        inline bool SpeedHack = false;
        inline float SpeedMultiplier = 1.5f;
        inline float FovChanger = 90.0f;
        inline bool Crosshair = false;
        inline float CrosshairSize = 5.0f;
        inline float CrosshairColor[3] = { 1.0f, 1.0f, 1.0f };
        inline bool InstantLadder = true;
        inline bool NoIdleKick = false;
        inline bool NoFog = false;
        inline bool AlwaysDay = false;
        inline bool AirControl = false;
        inline float AirControlStrength = 1.0f;
        inline bool WalkUnderwater = false;
        inline int  WalkUnderwaterKey = VK_F5;
        inline bool OceanGlide = false;
        inline int  OceanGlideKey = VK_F6;

        inline bool AirFreeze = false;
        inline int  AirFreezeKey = VK_F7;
    }

    namespace WeaponMods
    {
        inline bool FastScope = false;
        inline bool FastReload = false;
        inline bool QuickSwap = false;
        inline bool FastZoom = false;

        inline bool CustomAmmoColor = false;    
        inline bool BulletTracer = false;     
        inline float AmmoColor[3] = { 1.0f, 0.0f, 0.0f }; 
        inline float AmmoIntensity = 5.0f; 
    }

    namespace General
    {
        inline bool ShowMenu = false;
        inline bool ShowDebug = false;
        inline bool StreamProof = false;
    }

    namespace Keys
    {
        inline int MenuKey = VK_HOME;
        inline int DebugKey = VK_F1;
        inline int PanicKey = VK_END;
    }
}
