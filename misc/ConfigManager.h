#pragma once
#include "../Core/Config.h"
#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>

class ConfigManager
{
public:
    static bool Save(const std::string& configName)
    {
        std::filesystem::create_directory("configs");
        std::string filename = "configs/" + configName + ".cfg";

        std::ofstream file(filename);
        if (!file.is_open())
            return false;

        file << "[ESP]\n";
        file << "MasterEnabled=" << Config::ESP::MasterEnabled << "\n\n";

        // ESP - SHIPS 
        file << "[ESP.Ships]\n";
        file << "Enabled=" << Config::ESP::Ships::Enabled << "\n";
        file << "ShowDistance=" << Config::ESP::Ships::ShowDistance << "\n";
        file << "ShowName=" << Config::ESP::Ships::ShowName << "\n";
        file << "ShowHealth=" << Config::ESP::Ships::ShowHealth << "\n";
        file << "ShowHoles=" << Config::ESP::Ships::ShowHoles << "\n";
        file << "wholesZone=" << Config::ESP::Ships::wholesZone << "\n";  // AGREGADO
        file << "ShowWaterLevel=" << Config::ESP::Ships::ShowWaterLevel << "\n";
        file << "MaxDistance=" << Config::ESP::Ships::MaxDistance << "\n";
        file << "ColorR=" << Config::ESP::Ships::Color[0] << "\n";
        file << "ColorG=" << Config::ESP::Ships::Color[1] << "\n";
        file << "ColorB=" << Config::ESP::Ships::Color[2] << "\n\n";

        // ESP - PLAYERS 
        file << "[ESP.Players]\n";
        file << "Enabled=" << Config::ESP::Players::Enabled << "\n";
        file << "ShowBox=" << Config::ESP::Players::ShowBox << "\n";
        file << "ShowName=" << Config::ESP::Players::ShowName << "\n";
        file << "ShowDistance=" << Config::ESP::Players::ShowDistance << "\n";
        file << "ShowHealth=" << Config::ESP::Players::ShowHealth << "\n";
        file << "ShowLines=" << Config::ESP::Players::ShowLines << "\n";
        file << "ShowSkeleton=" << Config::ESP::Players::ShowSkeleton << "\n";
        file << "SkeletonThickness=" << Config::ESP::Players::SkeletonThickness << "\n";
        file << "SkeletonColorR=" << Config::ESP::Players::SkeletonColor[0] << "\n";
        file << "SkeletonColorG=" << Config::ESP::Players::SkeletonColor[1] << "\n";
        file << "SkeletonColorB=" << Config::ESP::Players::SkeletonColor[2] << "\n";
        file << "MaxDistance=" << Config::ESP::Players::MaxDistance << "\n";
        file << "ColorR=" << Config::ESP::Players::Color[0] << "\n";
        file << "ColorG=" << Config::ESP::Players::Color[1] << "\n";
        file << "ColorB=" << Config::ESP::Players::Color[2] << "\n";
        file << "BoxColorR=" << Config::ESP::Players::BoxColor[0] << "\n";
        file << "BoxColorG=" << Config::ESP::Players::BoxColor[1] << "\n";
        file << "BoxColorB=" << Config::ESP::Players::BoxColor[2] << "\n";
        file << "TextColorR=" << Config::ESP::Players::TextColor[0] << "\n";
        file << "TextColorG=" << Config::ESP::Players::TextColor[1] << "\n";
        file << "TextColorB=" << Config::ESP::Players::TextColor[2] << "\n";
        file << "LineColorR=" << Config::ESP::Players::LineColor[0] << "\n";
        file << "LineColorG=" << Config::ESP::Players::LineColor[1] << "\n";
        file << "LineColorB=" << Config::ESP::Players::LineColor[2] << "\n";
        file << "IgnoreTeammates=" << Config::ESP::Players::IgnoreTeammates << "\n\n";


        // ESP - ITEMS
        file << "[ESP.Items]\n";
        file << "Enabled=" << Config::ESP::Items::Enabled << "\n";
        file << "ShowDistance=" << Config::ESP::Items::ShowDistance << "\n";
        file << "ShowName=" << Config::ESP::Items::ShowName << "\n";
        file << "MaxDistance=" << Config::ESP::Items::MaxDistance << "\n";
        file << "ShowCommon=" << Config::ESP::Items::ShowCommon << "\n";
        file << "ShowRare=" << Config::ESP::Items::ShowRare << "\n";
        file << "ShowLegendary=" << Config::ESP::Items::ShowLegendary << "\n";
        file << "ShowMythical=" << Config::ESP::Items::ShowMythical << "\n";
        file << "ShowSpecial=" << Config::ESP::Items::ShowSpecial << "\n";
        file << "CommonColorR=" << Config::ESP::Items::CommonColor[0] << "\n";
        file << "CommonColorG=" << Config::ESP::Items::CommonColor[1] << "\n";
        file << "CommonColorB=" << Config::ESP::Items::CommonColor[2] << "\n";
        file << "RareColorR=" << Config::ESP::Items::RareColor[0] << "\n";
        file << "RareColorG=" << Config::ESP::Items::RareColor[1] << "\n";
        file << "RareColorB=" << Config::ESP::Items::RareColor[2] << "\n";
        file << "LegendaryColorR=" << Config::ESP::Items::LegendaryColor[0] << "\n";
        file << "LegendaryColorG=" << Config::ESP::Items::LegendaryColor[1] << "\n";
        file << "LegendaryColorB=" << Config::ESP::Items::LegendaryColor[2] << "\n";
        file << "MythicalColorR=" << Config::ESP::Items::MythicalColor[0] << "\n";
        file << "MythicalColorG=" << Config::ESP::Items::MythicalColor[1] << "\n";
        file << "MythicalColorB=" << Config::ESP::Items::MythicalColor[2] << "\n";
        file << "SpecialColorR=" << Config::ESP::Items::SpecialColor[0] << "\n";
        file << "SpecialColorG=" << Config::ESP::Items::SpecialColor[1] << "\n";
        file << "SpecialColorB=" << Config::ESP::Items::SpecialColor[2] << "\n\n";

        // ESP - HOSTILES
        file << "[ESP.Hostiles]\n";
        file << "Enabled=" << Config::ESP::Hostiles::Enabled << "\n";
        file << "ShowBox=" << Config::ESP::Hostiles::ShowBox << "\n";
        file << "ShowName=" << Config::ESP::Hostiles::ShowName << "\n";
        file << "ShowDistance=" << Config::ESP::Hostiles::ShowDistance << "\n";
        file << "ShowHealth=" << Config::ESP::Hostiles::ShowHealth << "\n";
        file << "ShowLines=" << Config::ESP::Hostiles::ShowLines << "\n";
        file << "ShowSkeleton=" << Config::ESP::Hostiles::ShowSkeleton << "\n";
        file << "SkeletonThickness=" << Config::ESP::Hostiles::SkeletonThickness << "\n";
        file << "SkeletonColorR=" << Config::ESP::Hostiles::SkeletonColor[0] << "\n";
        file << "SkeletonColorG=" << Config::ESP::Hostiles::SkeletonColor[1] << "\n";
        file << "SkeletonColorB=" << Config::ESP::Hostiles::SkeletonColor[2] << "\n";
        file << "MaxDistance=" << Config::ESP::Hostiles::MaxDistance << "\n";
        file << "ShowSkeletons=" << Config::ESP::Hostiles::ShowSkeletons << "\n";
        file << "ShowPhantoms=" << Config::ESP::Hostiles::ShowPhantoms << "\n";
        file << "ShowOceanCrawlers=" << Config::ESP::Hostiles::ShowOceanCrawlers << "\n";
        file << "ShowSirens=" << Config::ESP::Hostiles::ShowSirens << "\n";
        file << "ShowSharks=" << Config::ESP::Hostiles::ShowSharks << "\n";
        file << "ShowMegalodon=" << Config::ESP::Hostiles::ShowMegalodon << "\n";
        file << "ShowMermaids=" << Config::ESP::Hostiles::ShowMermaids << "\n";
        file << "BoxColorR=" << Config::ESP::Hostiles::BoxColor[0] << "\n";
        file << "BoxColorG=" << Config::ESP::Hostiles::BoxColor[1] << "\n";
        file << "BoxColorB=" << Config::ESP::Hostiles::BoxColor[2] << "\n";
        file << "TextColorR=" << Config::ESP::Hostiles::TextColor[0] << "\n";
        file << "TextColorG=" << Config::ESP::Hostiles::TextColor[1] << "\n";
        file << "TextColorB=" << Config::ESP::Hostiles::TextColor[2] << "\n";
        file << "LineColorR=" << Config::ESP::Hostiles::LineColor[0] << "\n";
        file << "LineColorG=" << Config::ESP::Hostiles::LineColor[1] << "\n";
        file << "LineColorB=" << Config::ESP::Hostiles::LineColor[2] << "\n";
        file << "HealthColorR=" << Config::ESP::Hostiles::HealthColor[0] << "\n";
        file << "HealthColorG=" << Config::ESP::Hostiles::HealthColor[1] << "\n";
        file << "HealthColorB=" << Config::ESP::Hostiles::HealthColor[2] << "\n\n";

        // AIMBOT
        file << "[Aimbot]\n";
        file << "Enabled=" << Config::Aimbot::Enabled << "\n";
        file << "DrawFOV=" << Config::Aimbot::DrawFOV << "\n";
        file << "DrawAimLine=" << Config::Aimbot::DrawAimLine << "\n";
        file << "FOV=" << Config::Aimbot::FOV << "\n";
        file << "Smoothing=" << Config::Aimbot::Smoothing << "\n";
        file << "AimKey=" << Config::Aimbot::AimKey << "\n";
        file << "VisibleOnly=" << Config::Aimbot::VisibleOnly << "\n";
        file << "TargetPlayers=" << Config::Aimbot::TargetPlayers << "\n";
        file << "TargetSkeletons=" << Config::Aimbot::TargetSkeletons << "\n";
        file << "AimBone=" << Config::Aimbot::AimBone << "\n";
        file << "MaxDistance=" << Config::Aimbot::MaxDistance << "\n";
        file << "FOVColorR=" << Config::Aimbot::FOVColor[0] << "\n";
        file << "FOVColorG=" << Config::Aimbot::FOVColor[1] << "\n";
        file << "FOVColorB=" << Config::Aimbot::FOVColor[2] << "\n";
        file << "AimLineColorR=" << Config::Aimbot::AimLineColor[0] << "\n";
        file << "AimLineColorG=" << Config::Aimbot::AimLineColor[1] << "\n";
        file << "AimLineColorB=" << Config::Aimbot::AimLineColor[2] << "\n";
        file << "IgnoreTeammates=" << Config::Aimbot::IgnoreTeammates << "\n\n";

        // SILENT AIM
        file << "[SilentAim]\n";
        file << "Enabled=" << Config::SilentAim::Enabled << "\n";
        file << "FOV=" << Config::SilentAim::FOV << "\n";
        file << "DrawFOV=" << Config::SilentAim::DrawFOV << "\n";
        file << "FOVColorR=" << Config::SilentAim::FOVColor[0] << "\n";
        file << "FOVColorG=" << Config::SilentAim::FOVColor[1] << "\n";
        file << "FOVColorB=" << Config::SilentAim::FOVColor[2] << "\n";
        file << "TargetPlayers=" << Config::SilentAim::TargetPlayers << "\n";
        file << "TargetSkeletons=" << Config::SilentAim::TargetSkeletons << "\n";
        file << "TargetTeammates=" << Config::SilentAim::TargetTeammates << "\n";
        file << "TargetEnemies=" << Config::SilentAim::TargetEnemies << "\n";
        file << "MaxDistance=" << Config::SilentAim::MaxDistance << "\n";
        file << "ActivationKey=" << Config::SilentAim::ActivationKey << "\n";
        file << "SilentAimAnyAngle=" << Config::SilentAim::SilentAimAnyAngle << "\n";
        file << "UsePrediction=" << Config::SilentAim::UsePrediction << "\n";
        file << "PredictionSmoothing=" << Config::SilentAim::PredictionSmoothing << "\n\n";

        // MISC
        file << "[Misc]\n";
        file << "NoRecoil=" << Config::Misc::NoRecoil << "\n";
        file << "NoSpread=" << Config::Misc::NoSpread << "\n";
        file << "SpeedHack=" << Config::Misc::SpeedHack << "\n";
        file << "SpeedMultiplier=" << Config::Misc::SpeedMultiplier << "\n";
        file << "FovChanger=" << Config::Misc::FovChanger << "\n";
        file << "Crosshair=" << Config::Misc::Crosshair << "\n";
        file << "CrosshairSize=" << Config::Misc::CrosshairSize << "\n";
        file << "CrosshairColorR=" << Config::Misc::CrosshairColor[0] << "\n";
        file << "CrosshairColorG=" << Config::Misc::CrosshairColor[1] << "\n";
        file << "CrosshairColorB=" << Config::Misc::CrosshairColor[2] << "\n";
        file << "InstantLadder=" << Config::Misc::InstantLadder << "\n";
        file << "NoIdleKick=" << Config::Misc::NoIdleKick << "\n";
        file << "AlwaysDay=" << Config::Misc::AlwaysDay << "\n";
        file << "AirControl=" << Config::Misc::AirControl << "\n";
        file << "AirControlStrength=" << Config::Misc::AirControlStrength << "\n";
        file << "NoFog=" << Config::Misc::NoFog << "\n";
        file << "WalkUnderwater=" << Config::Misc::WalkUnderwater << "\n";
        file << "WalkUnderwaterKey=" << Config::Misc::WalkUnderwaterKey << "\n";
        file << "OceanGlide=" << Config::Misc::OceanGlide << "\n";
        file << "OceanGlideKey=" << Config::Misc::OceanGlideKey << "\n\n";

        file << "[WeaponMods]\n";
        file << "FastScope=" << Config::WeaponMods::FastScope << "\n";
        file << "FastReload=" << Config::WeaponMods::FastReload << "\n";
        file << "QuickSwap=" << Config::WeaponMods::QuickSwap << "\n";
        file << "FastZoom=" << Config::WeaponMods::FastZoom << "\n";
        file << "CustomAmmoColor=" << Config::WeaponMods::CustomAmmoColor << "\n";
        file << "BulletTracer=" << Config::WeaponMods::BulletTracer << "\n";
        file << "AmmoColorR=" << Config::WeaponMods::AmmoColor[0] << "\n";
        file << "AmmoColorG=" << Config::WeaponMods::AmmoColor[1] << "\n";
        file << "AmmoColorB=" << Config::WeaponMods::AmmoColor[2] << "\n";
        file << "AmmoIntensity=" << Config::WeaponMods::AmmoIntensity << "\n\n";

        // GENERAL
        file << "[General]\n";
        file << "StreamProof=" << Config::General::StreamProof << "\n";

        file.close();
        return true;
    }

    static bool Load(const std::string& configName)
    {
        std::string filename = "configs/" + configName + ".cfg";

        std::ifstream file(filename);
        if (!file.is_open())
            return false;

        std::string line;
        std::string currentSection;

        while (std::getline(file, line))
        {
            // Trim whitespace
            line.erase(0, line.find_first_not_of(" \t\r\n"));
            line.erase(line.find_last_not_of(" \t\r\n") + 1);

            if (line.empty() || line[0] == '#' || line[0] == ';')
                continue;

            // Check for section
            if (line[0] == '[' && line[line.length() - 1] == ']')
            {
                currentSection = line.substr(1, line.length() - 2);
                continue;
            }

            size_t pos = line.find('=');
            if (pos != std::string::npos)
            {
                std::string key = line.substr(0, pos);
                std::string value = line.substr(pos + 1);

                if (currentSection == "ESP")
                {
                    if (key == "MasterEnabled") Config::ESP::MasterEnabled = (value == "1");
                }
                // ESP.Ships 
                else if (currentSection == "ESP.Ships")
                {
                    if (key == "Enabled") Config::ESP::Ships::Enabled = (value == "1");
                    else if (key == "ShowDistance") Config::ESP::Ships::ShowDistance = (value == "1");
                    else if (key == "ShowName") Config::ESP::Ships::ShowName = (value == "1");
                    else if (key == "ShowHealth") Config::ESP::Ships::ShowHealth = (value == "1");
                    else if (key == "ShowHoles") Config::ESP::Ships::ShowHoles = (value == "1");
                    else if (key == "wholesZone") Config::ESP::Ships::wholesZone = (value == "1");  // AGREGADO
                    else if (key == "ShowWaterLevel") Config::ESP::Ships::ShowWaterLevel = (value == "1");
                    else if (key == "MaxDistance") Config::ESP::Ships::MaxDistance = std::stof(value);
                    else if (key == "ColorR") Config::ESP::Ships::Color[0] = std::stof(value);
                    else if (key == "ColorG") Config::ESP::Ships::Color[1] = std::stof(value);
                    else if (key == "ColorB") Config::ESP::Ships::Color[2] = std::stof(value);
                }
                // ESP.Players
                else if (currentSection == "ESP.Players")
                {
                    if (key == "Enabled") Config::ESP::Players::Enabled = (value == "1");
                    else if (key == "ShowBox") Config::ESP::Players::ShowBox = (value == "1");
                    else if (key == "ShowName") Config::ESP::Players::ShowName = (value == "1");
                    else if (key == "ShowDistance") Config::ESP::Players::ShowDistance = (value == "1");
                    else if (key == "ShowHealth") Config::ESP::Players::ShowHealth = (value == "1");
                    else if (key == "ShowLines") Config::ESP::Players::ShowLines = (value == "1");
                    else if (key == "ShowSkeleton") Config::ESP::Players::ShowSkeleton = (value == "1");
                    else if (key == "SkeletonThickness") Config::ESP::Players::SkeletonThickness = std::stof(value);
                    else if (key == "SkeletonColorR") Config::ESP::Players::SkeletonColor[0] = std::stof(value);
                    else if (key == "SkeletonColorG") Config::ESP::Players::SkeletonColor[1] = std::stof(value);
                    else if (key == "SkeletonColorB") Config::ESP::Players::SkeletonColor[2] = std::stof(value);
                    else if (key == "MaxDistance") Config::ESP::Players::MaxDistance = std::stof(value);
                    else if (key == "ColorR") Config::ESP::Players::Color[0] = std::stof(value);
                    else if (key == "ColorG") Config::ESP::Players::Color[1] = std::stof(value);
                    else if (key == "ColorB") Config::ESP::Players::Color[2] = std::stof(value);
                    else if (key == "BoxColorR") Config::ESP::Players::BoxColor[0] = std::stof(value);
                    else if (key == "BoxColorG") Config::ESP::Players::BoxColor[1] = std::stof(value);
                    else if (key == "BoxColorB") Config::ESP::Players::BoxColor[2] = std::stof(value);
                    else if (key == "TextColorR") Config::ESP::Players::TextColor[0] = std::stof(value);
                    else if (key == "TextColorG") Config::ESP::Players::TextColor[1] = std::stof(value);
                    else if (key == "TextColorB") Config::ESP::Players::TextColor[2] = std::stof(value);
                    else if (key == "LineColorR") Config::ESP::Players::LineColor[0] = std::stof(value);
                    else if (key == "LineColorG") Config::ESP::Players::LineColor[1] = std::stof(value);
                    else if (key == "LineColorB") Config::ESP::Players::LineColor[2] = std::stof(value);
                    else if (key == "IgnoreTeammates") Config::ESP::Players::IgnoreTeammates = (value == "1");
                }
                // ESP.Items
                else if (currentSection == "ESP.Items")
                {
                    if (key == "Enabled") Config::ESP::Items::Enabled = (value == "1");
                    else if (key == "ShowDistance") Config::ESP::Items::ShowDistance = (value == "1");
                    else if (key == "ShowName") Config::ESP::Items::ShowName = (value == "1");
                    else if (key == "MaxDistance") Config::ESP::Items::MaxDistance = std::stof(value);
                    else if (key == "ShowCommon") Config::ESP::Items::ShowCommon = (value == "1");
                    else if (key == "ShowRare") Config::ESP::Items::ShowRare = (value == "1");
                    else if (key == "ShowLegendary") Config::ESP::Items::ShowLegendary = (value == "1");
                    else if (key == "ShowMythical") Config::ESP::Items::ShowMythical = (value == "1");
                    else if (key == "ShowSpecial") Config::ESP::Items::ShowSpecial = (value == "1");
                    else if (key == "CommonColorR") Config::ESP::Items::CommonColor[0] = std::stof(value);
                    else if (key == "CommonColorG") Config::ESP::Items::CommonColor[1] = std::stof(value);
                    else if (key == "CommonColorB") Config::ESP::Items::CommonColor[2] = std::stof(value);
                    else if (key == "RareColorR") Config::ESP::Items::RareColor[0] = std::stof(value);
                    else if (key == "RareColorG") Config::ESP::Items::RareColor[1] = std::stof(value);
                    else if (key == "RareColorB") Config::ESP::Items::RareColor[2] = std::stof(value);
                    else if (key == "LegendaryColorR") Config::ESP::Items::LegendaryColor[0] = std::stof(value);
                    else if (key == "LegendaryColorG") Config::ESP::Items::LegendaryColor[1] = std::stof(value);
                    else if (key == "LegendaryColorB") Config::ESP::Items::LegendaryColor[2] = std::stof(value);
                    else if (key == "MythicalColorR") Config::ESP::Items::MythicalColor[0] = std::stof(value);
                    else if (key == "MythicalColorG") Config::ESP::Items::MythicalColor[1] = std::stof(value);
                    else if (key == "MythicalColorB") Config::ESP::Items::MythicalColor[2] = std::stof(value);
                    else if (key == "SpecialColorR") Config::ESP::Items::SpecialColor[0] = std::stof(value);
                    else if (key == "SpecialColorG") Config::ESP::Items::SpecialColor[1] = std::stof(value);
                    else if (key == "SpecialColorB") Config::ESP::Items::SpecialColor[2] = std::stof(value);
                }
                // ESP.Hostiles
                else if (currentSection == "ESP.Hostiles")
                {
                    if (key == "Enabled") Config::ESP::Hostiles::Enabled = (value == "1");
                    else if (key == "ShowBox") Config::ESP::Hostiles::ShowBox = (value == "1");
                    else if (key == "ShowName") Config::ESP::Hostiles::ShowName = (value == "1");
                    else if (key == "ShowDistance") Config::ESP::Hostiles::ShowDistance = (value == "1");
                    else if (key == "ShowHealth") Config::ESP::Hostiles::ShowHealth = (value == "1");
                    else if (key == "ShowLines") Config::ESP::Hostiles::ShowLines = (value == "1");
                    else if (key == "ShowSkeleton") Config::ESP::Hostiles::ShowSkeleton = (value == "1");
                    else if (key == "SkeletonThickness") Config::ESP::Hostiles::SkeletonThickness = std::stof(value);
                    else if (key == "SkeletonColorR") Config::ESP::Hostiles::SkeletonColor[0] = std::stof(value);
                    else if (key == "SkeletonColorG") Config::ESP::Hostiles::SkeletonColor[1] = std::stof(value);
                    else if (key == "SkeletonColorB") Config::ESP::Hostiles::SkeletonColor[2] = std::stof(value);
                    else if (key == "MaxDistance") Config::ESP::Hostiles::MaxDistance = std::stof(value);
                    else if (key == "ShowSkeletons") Config::ESP::Hostiles::ShowSkeletons = (value == "1");
                    else if (key == "ShowPhantoms") Config::ESP::Hostiles::ShowPhantoms = (value == "1");
                    else if (key == "ShowOceanCrawlers") Config::ESP::Hostiles::ShowOceanCrawlers = (value == "1");
                    else if (key == "ShowSirens") Config::ESP::Hostiles::ShowSirens = (value == "1");
                    else if (key == "ShowSharks") Config::ESP::Hostiles::ShowSharks = (value == "1");
                    else if (key == "ShowMegalodon") Config::ESP::Hostiles::ShowMegalodon = (value == "1");
                    else if (key == "ShowMermaids") Config::ESP::Hostiles::ShowMermaids = (value == "1");
                    else if (key == "BoxColorR") Config::ESP::Hostiles::BoxColor[0] = std::stof(value);
                    else if (key == "BoxColorG") Config::ESP::Hostiles::BoxColor[1] = std::stof(value);
                    else if (key == "BoxColorB") Config::ESP::Hostiles::BoxColor[2] = std::stof(value);
                    else if (key == "TextColorR") Config::ESP::Hostiles::TextColor[0] = std::stof(value);
                    else if (key == "TextColorG") Config::ESP::Hostiles::TextColor[1] = std::stof(value);
                    else if (key == "TextColorB") Config::ESP::Hostiles::TextColor[2] = std::stof(value);
                    else if (key == "LineColorR") Config::ESP::Hostiles::LineColor[0] = std::stof(value);
                    else if (key == "LineColorG") Config::ESP::Hostiles::LineColor[1] = std::stof(value);
                    else if (key == "LineColorB") Config::ESP::Hostiles::LineColor[2] = std::stof(value);
                    else if (key == "HealthColorR") Config::ESP::Hostiles::HealthColor[0] = std::stof(value);
                    else if (key == "HealthColorG") Config::ESP::Hostiles::HealthColor[1] = std::stof(value);
                    else if (key == "HealthColorB") Config::ESP::Hostiles::HealthColor[2] = std::stof(value);
                }
                // Aimbot
                else if (currentSection == "Aimbot")
                {
                    if (key == "Enabled") Config::Aimbot::Enabled = (value == "1");
                    else if (key == "DrawFOV") Config::Aimbot::DrawFOV = (value == "1");
                    else if (key == "DrawAimLine") Config::Aimbot::DrawAimLine = (value == "1");
                    else if (key == "FOV") Config::Aimbot::FOV = std::stof(value);
                    else if (key == "Smoothing") Config::Aimbot::Smoothing = std::stof(value);
                    else if (key == "AimKey") Config::Aimbot::AimKey = std::stoi(value);
                    else if (key == "VisibleOnly") Config::Aimbot::VisibleOnly = (value == "1");
                    else if (key == "TargetPlayers") Config::Aimbot::TargetPlayers = (value == "1");
                    else if (key == "TargetSkeletons") Config::Aimbot::TargetSkeletons = (value == "1");
                    else if (key == "AimBone") Config::Aimbot::AimBone = std::stoi(value);
                    else if (key == "MaxDistance") Config::Aimbot::MaxDistance = std::stof(value);
                    else if (key == "FOVColorR") Config::Aimbot::FOVColor[0] = std::stof(value);
                    else if (key == "FOVColorG") Config::Aimbot::FOVColor[1] = std::stof(value);
                    else if (key == "FOVColorB") Config::Aimbot::FOVColor[2] = std::stof(value);
                    else if (key == "AimLineColorR") Config::Aimbot::AimLineColor[0] = std::stof(value);
                    else if (key == "AimLineColorG") Config::Aimbot::AimLineColor[1] = std::stof(value);
                    else if (key == "AimLineColorB") Config::Aimbot::AimLineColor[2] = std::stof(value);
                    else if (key == "IgnoreTeammates") Config::Aimbot::IgnoreTeammates = (value == "1");
                }

                // Silent Aim
                else if (currentSection == "SilentAim")
                {
                    if (key == "Enabled") Config::SilentAim::Enabled = (value == "1");
                    else if (key == "FOV") Config::SilentAim::FOV = std::stof(value);
                    else if (key == "DrawFOV") Config::SilentAim::DrawFOV = (value == "1");
                    else if (key == "FOVColorR") Config::SilentAim::FOVColor[0] = std::stof(value);
                    else if (key == "FOVColorG") Config::SilentAim::FOVColor[1] = std::stof(value);
                    else if (key == "FOVColorB") Config::SilentAim::FOVColor[2] = std::stof(value);
                    else if (key == "TargetPlayers") Config::SilentAim::TargetPlayers = (value == "1");
                    else if (key == "TargetSkeletons") Config::SilentAim::TargetSkeletons = (value == "1");
                    else if (key == "TargetTeammates") Config::SilentAim::TargetTeammates = (value == "1");
                    else if (key == "TargetEnemies") Config::SilentAim::TargetEnemies = (value == "1");
                    else if (key == "MaxDistance") Config::SilentAim::MaxDistance = std::stof(value);
                    else if (key == "ActivationKey") Config::SilentAim::ActivationKey = std::stoi(value);
                    else if (key == "SilentAimAnyAngle") Config::SilentAim::SilentAimAnyAngle = (value == "1");
                    else if (key == "UsePrediction") Config::SilentAim::UsePrediction = (value == "1");
                    else if (key == "PredictionSmoothing") Config::SilentAim::PredictionSmoothing = std::stof(value);
                }


                // Misc
                else if (currentSection == "Misc")
                {
                    if (key == "NoRecoil") Config::Misc::NoRecoil = (value == "1");
                    else if (key == "NoSpread") Config::Misc::NoSpread = (value == "1");
                    else if (key == "SpeedHack") Config::Misc::SpeedHack = (value == "1");
                    else if (key == "SpeedMultiplier") Config::Misc::SpeedMultiplier = std::stof(value);
                    else if (key == "FovChanger") Config::Misc::FovChanger = std::stof(value);
                    else if (key == "Crosshair") Config::Misc::Crosshair = (value == "1");
                    else if (key == "CrosshairSize") Config::Misc::CrosshairSize = std::stof(value);
                    else if (key == "CrosshairColorR") Config::Misc::CrosshairColor[0] = std::stof(value);
                    else if (key == "CrosshairColorG") Config::Misc::CrosshairColor[1] = std::stof(value);
                    else if (key == "CrosshairColorB") Config::Misc::CrosshairColor[2] = std::stof(value);
                    else if (key == "InstantLadder") Config::Misc::InstantLadder = (value == "1");
                    else if (key == "NoIdleKick") Config::Misc::NoIdleKick = (value == "1");
                    else if (key == "AlwaysDay") Config::Misc::AlwaysDay = (value == "1");
                    else if (key == "AirControl") Config::Misc::AirControl = (value == "1");
                    else if (key == "AirControlStrength") Config::Misc::AirControlStrength = std::stof(value);
                    else if (key == "NoFog") Config::Misc::NoFog = (value == "1");
                    else if (key == "WalkUnderwater") Config::Misc::WalkUnderwater = (value == "1");
                    else if (key == "WalkUnderwaterKey") Config::Misc::WalkUnderwaterKey = std::stoi(value);
                    else if (key == "OceanGlide") Config::Misc::OceanGlide = (value == "1");
                    else if (key == "OceanGlideKey") Config::Misc::OceanGlideKey = std::stoi(value);
                }

                // WEAPON MODS
                else if (currentSection == "WeaponMods")
                {
                    if (key == "FastScope") Config::WeaponMods::FastScope = (value == "1");
                    else if (key == "FastReload") Config::WeaponMods::FastReload = (value == "1");
                    else if (key == "QuickSwap") Config::WeaponMods::QuickSwap = (value == "1");
                    else if (key == "FastZoom") Config::WeaponMods::FastZoom = (value == "1");
                    else if (key == "CustomAmmoColor") Config::WeaponMods::CustomAmmoColor = (value == "1");
                    else if (key == "BulletTracer") Config::WeaponMods::BulletTracer = (value == "1");
                    else if (key == "AmmoColorR") Config::WeaponMods::AmmoColor[0] = std::stof(value);
                    else if (key == "AmmoColorG") Config::WeaponMods::AmmoColor[1] = std::stof(value);
                    else if (key == "AmmoColorB") Config::WeaponMods::AmmoColor[2] = std::stof(value);
                    else if (key == "AmmoIntensity") Config::WeaponMods::AmmoIntensity = std::stof(value);
                }

                else if (currentSection == "General")
                {
                    if (key == "StreamProof") Config::General::StreamProof = (value == "1");
                }
            }
        }

        file.close();
        return true;
    }
};
