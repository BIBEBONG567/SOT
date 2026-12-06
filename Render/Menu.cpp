#include "Menu.h"
#include "../Core/Config.h"
#include "../misc/ConfigManager.h"
#include <filesystem>
#include <iostream>
#include <thread>

void Menu::Render()
{
    if (!Config::General::ShowMenu)
        return;

    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.Colors[ImGuiCol_TitleBg] = ImVec4(0.1f, 0.1f, 0.15f, 1.0f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.15f, 0.15f, 0.2f, 1.0f);
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.17f, 0.95f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.2f, 0.2f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.3f, 0.3f, 0.4f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.4f, 0.4f, 0.5f, 1.0f);

    ImGui::SetNextWindowSize(ImVec2(700, 500), ImGuiCond_FirstUseEver);
    ImGui::Begin("Poltergeist - Sea of Thieves", &Config::General::ShowMenu, ImGuiWindowFlags_NoCollapse);

    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]); // Font normal
    ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "SoT - Poltergeist");
    ImGui::SameLine();
    ImGui::TextDisabled("| Developed by samir3632");
    ImGui::Separator();
    ImGui::PopFont();

    ImGui::BeginChild("TabButtons", ImVec2(150, 0), true);
    {
        if (ImGui::Button("ESP", ImVec2(130, 40)))
            m_CurrentTab = TAB_ESP;

        if (ImGui::Button("Aimbot", ImVec2(130, 40)))
            m_CurrentTab = TAB_AIMBOT;

        if (ImGui::Button("Misc", ImVec2(130, 40)))
            m_CurrentTab = TAB_MISC;

        if (ImGui::Button("Config", ImVec2(130, 40)))
            m_CurrentTab = TAB_CONFIG;

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextDisabled("FPS: %. 1f", ImGui::GetIO().Framerate);
    }
    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::BeginChild("TabContent", ImVec2(0, 0), true);
    {
        switch (m_CurrentTab)
        {
        case TAB_ESP:
            RenderESPTab();
            break;
        case TAB_AIMBOT:
            RenderAimbotTab();
            break;
        case TAB_MISC:
            RenderMiscTab();
            break;
        case TAB_CONFIG:
            RenderConfigTab();
            break;
        }
    }
    ImGui::EndChild();

    ImGui::End();
}

// TAB:  ESP
void Menu::RenderESPTab()
{
    ImGui::Text("ESP Settings");
    ImGui::Separator();

    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 0.0f, 1.0f));
    ImGui::Checkbox("MASTER ESP TOGGLE", &Config::ESP::MasterEnabled);
    ImGui::PopStyleColor();
    ImGui::TextDisabled("Disables ALL ESP rendering when unchecked");
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::CollapsingHeader("Ships ESP", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox("Enable Ships ESP", &Config::ESP::Ships::Enabled);
        ImGui::Checkbox("Show Distance", &Config::ESP::Ships::ShowDistance);
        ImGui::Checkbox("Show Name", &Config::ESP::Ships::ShowName);
        ImGui::Checkbox("Show Water Level", &Config::ESP::Ships::ShowWaterLevel);
        ImGui::Checkbox("Show holes", &Config::ESP::Ships::ShowHoles);
        ImGui::Checkbox("Show holes Zone", &Config::ESP::Ships::wholesZone);

        ImGui::SliderFloat("Max Distance (m)", &Config::ESP::Ships::MaxDistance, 100.0f, 10000.0f, "%.0f");
        ImGui::ColorEdit3("Ships Color", Config::ESP::Ships::Color);
    }

    ImGui::Spacing();

    if (ImGui::CollapsingHeader("Players ESP", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox("Enable Players ESP", &Config::ESP::Players::Enabled);
        ImGui::Checkbox("Show Box", &Config::ESP::Players::ShowBox);
        ImGui::Checkbox("Show Name##Players", &Config::ESP::Players::ShowName);
        ImGui::Checkbox("Show Distance##Players", &Config::ESP::Players::ShowDistance);
        ImGui::Checkbox("Show Health##Players", &Config::ESP::Players::ShowHealth);
        ImGui::Checkbox("Show Lines##Players", &Config::ESP::Players::ShowLines);
        ImGui::Separator();
        ImGui::Text("Team Settings:");
        ImGui::Checkbox("Ignore Teammates (Crew)##Players", &Config::ESP::Players::IgnoreTeammates);
        ImGui::TextDisabled("Hide ESP for your crew members");

        ImGui::Separator();
        ImGui::Text("Skeleton ESP:");
        ImGui::Checkbox("Show Skeleton##Players", &Config::ESP::Players::ShowSkeleton);
        if (Config::ESP::Players::ShowSkeleton)
        {
            ImGui::SliderFloat("Skeleton Thickness##Players", &Config::ESP::Players::SkeletonThickness, 0.5f, 5.0f, "%.1f");
            ImGui::ColorEdit3("Skeleton Color##Players", Config::ESP::Players::SkeletonColor);
        }
        ImGui::Separator();

        ImGui::SliderFloat("Max Distance##Players", &Config::ESP::Players::MaxDistance, 50.0f, 1000.0f, "%.0f m");
        ImGui::ColorEdit3("Box Color", Config::ESP::Players::BoxColor);
        ImGui::ColorEdit3("Text Color", Config::ESP::Players::TextColor);
        ImGui::ColorEdit3("Line Color", Config::ESP::Players::LineColor);
    }

    ImGui::Spacing();

    if (ImGui::CollapsingHeader("Items/Loot ESP", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox("Enable Items ESP", &Config::ESP::Items::Enabled);
        ImGui::Checkbox("Show Distance##Items", &Config::ESP::Items::ShowDistance);
        ImGui::Checkbox("Show Name##Items", &Config::ESP::Items::ShowName);

        ImGui::SliderFloat("Max Distance##Items", &Config::ESP::Items::MaxDistance, 50.0f, 500.0f, "%.0f m");

        ImGui::Separator();
        ImGui::Text("Rarity Filters:");
        ImGui::Checkbox("Common (Gray)", &Config::ESP::Items::ShowCommon);
        ImGui::Checkbox("Rare (Green)", &Config::ESP::Items::ShowRare);
        ImGui::Checkbox("Legendary (Blue)", &Config::ESP::Items::ShowLegendary);
        ImGui::Checkbox("Mythical (Purple)", &Config::ESP::Items::ShowMythical);
        ImGui::Checkbox("Special (Gold)", &Config::ESP::Items::ShowSpecial);

        ImGui::Separator();
        ImGui::Text("Rarity Colors:");
        ImGui::ColorEdit3("Common Color", Config::ESP::Items::CommonColor);
        ImGui::ColorEdit3("Rare Color", Config::ESP::Items::RareColor);
        ImGui::ColorEdit3("Legendary Color", Config::ESP::Items::LegendaryColor);
        ImGui::ColorEdit3("Mythical Color", Config::ESP::Items::MythicalColor);
        ImGui::ColorEdit3("Special Color", Config::ESP::Items::SpecialColor);
    }

    ImGui::Spacing();

    if (ImGui::CollapsingHeader("Hostiles/Skeletons ESP", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox("Enable Hostiles ESP", &Config::ESP::Hostiles::Enabled);
        ImGui::Checkbox("Show Box##Hostiles", &Config::ESP::Hostiles::ShowBox);
        ImGui::Checkbox("Show Name##Hostiles", &Config::ESP::Hostiles::ShowName);
        ImGui::Checkbox("Show Distance##Hostiles", &Config::ESP::Hostiles::ShowDistance);
        ImGui::Checkbox("Show Health##Hostiles", &Config::ESP::Hostiles::ShowHealth);
        ImGui::Checkbox("Show Lines##Hostiles", &Config::ESP::Hostiles::ShowLines);

        ImGui::Separator();
        ImGui::Text("Skeleton ESP:");
        ImGui::Checkbox("Show Skeleton##Hostiles", &Config::ESP::Hostiles::ShowSkeleton);
        if (Config::ESP::Hostiles::ShowSkeleton)
        {
            ImGui::SliderFloat("Skeleton Thickness##Hostiles", &Config::ESP::Hostiles::SkeletonThickness, 0.5f, 5.0f, "%.1f");
            ImGui::ColorEdit3("Skeleton Color##Hostiles", Config::ESP::Hostiles::SkeletonColor);
        }
        ImGui::Separator();

        ImGui::SliderFloat("Max Distance##Hostiles", &Config::ESP::Hostiles::MaxDistance, 50.0f, 500.0f, "%.0f m");

        ImGui::Separator();
        ImGui::Text("Type Filters:");
        ImGui::Checkbox("Skeletons", &Config::ESP::Hostiles::ShowSkeletons);
        ImGui::SameLine();
        ImGui::Checkbox("Phantoms", &Config::ESP::Hostiles::ShowPhantoms);
        ImGui::Checkbox("Ocean Crawlers", &Config::ESP::Hostiles::ShowOceanCrawlers);
        ImGui::SameLine();
        ImGui::Checkbox("Sirens", &Config::ESP::Hostiles::ShowSirens);
        ImGui::Checkbox("Sharks", &Config::ESP::Hostiles::ShowSharks);
        ImGui::SameLine();
        ImGui::Checkbox("Megalodon", &Config::ESP::Hostiles::ShowMegalodon);
        ImGui::Checkbox("Mermaids (Neutral)", &Config::ESP::Hostiles::ShowMermaids);

        ImGui::Separator();
        ImGui::Text("Colors:");
        ImGui::ColorEdit3("Box Color##Hostiles", Config::ESP::Hostiles::BoxColor);
        ImGui::ColorEdit3("Text Color##Hostiles", Config::ESP::Hostiles::TextColor);
        ImGui::ColorEdit3("Line Color##Hostiles", Config::ESP::Hostiles::LineColor);
    }
}

// TAB:  AIMBOT
void Menu::RenderAimbotTab()
{
    ImGui::Text("Aimbot Settings");
    ImGui::Separator();

    ImGui::Checkbox("Enable Aimbot", &Config::Aimbot::Enabled);

    if (Config::Aimbot::Enabled)
    {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Visuals:");

        ImGui::Checkbox("Draw FOV Circle", &Config::Aimbot::DrawFOV);
        if (Config::Aimbot::DrawFOV)
        {
            ImGui::ColorEdit3("FOV Color", Config::Aimbot::FOVColor);
        }

        ImGui::Checkbox("Draw Aim Line", &Config::Aimbot::DrawAimLine);
        if (Config::Aimbot::DrawAimLine)
        {
            ImGui::ColorEdit3("Aim Line Color", Config::Aimbot::AimLineColor);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Settings:");

        ImGui::SliderFloat("FOV Size", &Config::Aimbot::FOV, 10.0f, 500.0f, "%.0f");
        ImGui::SliderFloat("Smoothing", &Config::Aimbot::Smoothing, 1.0f, 20.0f, "%.1f");
        ImGui::SliderFloat("Max Distance (m)", &Config::Aimbot::MaxDistance, 50.0f, 500.0f, "%.0f");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Activation Key:");

        const char* keyName = GetKeyName(Config::Aimbot::AimKey);
        ImGui::Text("Current Key: %s", keyName);

        static bool isWaitingForKey = false;

        if (!isWaitingForKey)
        {
            if (ImGui::Button("Change Key", ImVec2(200, 30)))
            {
                isWaitingForKey = true;
            }
        }
        else
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.6f, 0.1f, 1.0f));
            ImGui::Button("Press any key...", ImVec2(200, 30));
            ImGui::PopStyleColor(2);

            for (int vk = 0x01; vk <= 0xFE; vk++)
            {
                if (vk == VK_ESCAPE || vk == VK_INSERT || vk == VK_F1 || vk == VK_END)
                    continue;

                if (GetAsyncKeyState(vk) & 0x8000)
                {
                    Config::Aimbot::AimKey = vk;
                    isWaitingForKey = false;
                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                    break;
                }
            }
        }

        ImGui::Spacing();
        ImGui::TextDisabled("Common keys: Left Mouse, Right Mouse, Shift, Ctrl, Alt");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Targets:");

        ImGui::Checkbox("Target Players", &Config::Aimbot::TargetPlayers);
        ImGui::Checkbox("Target Skeletons", &Config::Aimbot::TargetSkeletons);
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Team Settings:");
        ImGui::Checkbox("Ignore Teammates (Crew)", &Config::Aimbot::IgnoreTeammates);
        ImGui::TextDisabled("Don't aim at your crew members");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Aim Key:  Right Mouse Button");
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Tip: Lower smoothing = faster aim");
    }
    else
    {
        ImGui::TextDisabled("Aimbot is currently disabled");
    }

    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
    ImGui::Text("SILENT AIM");
    ImGui::PopStyleColor();
    ImGui::Separator();

    ImGui::Checkbox("Enable Silent Aim", &Config::SilentAim::Enabled);

    if (Config::SilentAim::Enabled)
    {
        ImGui::TextDisabled("Silent Aim redirects bullets to targets without moving your view");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Visuals:");

        ImGui::Checkbox("Draw FOV Circle##Silent", &Config::SilentAim::DrawFOV);
        if (Config::SilentAim::DrawFOV)
        {
            ImGui::ColorEdit3("FOV Color##Silent", Config::SilentAim::FOVColor);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Settings:");

        ImGui::SliderFloat("FOV Size##Silent", &Config::SilentAim::FOV, 1.0f, 300.0f, "%.1f deg");
        ImGui::SliderFloat("Max Distance (m)##Silent", &Config::SilentAim::MaxDistance, 50.0f, 500.0f, "%.0f");

        ImGui::Checkbox("Any Angle (Ignore FOV)", &Config::SilentAim::SilentAimAnyAngle);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
            ImGui::TextUnformatted("When enabled, Silent Aim will lock onto the closest target regardless of where you're looking. FOV circle is ignored - targets the nearest enemy by distance.");
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Prediction:");

        ImGui::Checkbox("Use Velocity Prediction", &Config::SilentAim::UsePrediction);
        if (Config::SilentAim::UsePrediction)
        {
            ImGui::SliderFloat("Prediction Smoothing", &Config::SilentAim::PredictionSmoothing, 0.05f, 0.5f, "%.2f");
            ImGui::TextDisabled("Lower = smoother but slower to react, Higher = faster but jittery");
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Activation Key:");

        const char* silentKeyName = GetKeyName(Config::SilentAim::ActivationKey);
        ImGui::Text("Current Key: %s", silentKeyName);

        static bool isWaitingForSilentKey = false;

        if (!isWaitingForSilentKey)
        {
            if (ImGui::Button("Change Key##Silent", ImVec2(200, 30)))
            {
                isWaitingForSilentKey = true;
            }
        }
        else
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.6f, 0.1f, 1.0f));
            ImGui::Button("Press any key...##Silent", ImVec2(200, 30));
            ImGui::PopStyleColor(2);

            for (int vk = 0x01; vk <= 0xFE; vk++)
            {
                if (vk == VK_ESCAPE || vk == VK_INSERT || vk == VK_F1 || vk == VK_END)
                    continue;

                if (GetAsyncKeyState(vk) & 0x8000)
                {
                    Config::SilentAim::ActivationKey = vk;
                    isWaitingForSilentKey = false;
                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                    break;
                }
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Targets:");

        ImGui::Checkbox("Target Players##Silent", &Config::SilentAim::TargetPlayers);
        ImGui::Checkbox("Target Skeletons##Silent", &Config::SilentAim::TargetSkeletons);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Team Settings:");

        ImGui::Checkbox("Target Teammates##Silent", &Config::SilentAim::TargetTeammates);
        ImGui::Checkbox("Target Enemies##Silent", &Config::SilentAim::TargetEnemies);
        ImGui::TextDisabled("Usually keep 'Target Teammates' OFF and 'Target Enemies' ON");

        ImGui::Spacing();
        ImGui::Separator();

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
        ImGui::TextWrapped("Warning: Silent Aim writes to camera rotation memory. "
            "It cannot be used simultaneously with normal Aimbot for the same targets.");
        ImGui::PopStyleColor();
    }
    else
    {
        ImGui::TextDisabled("Silent Aim is currently disabled");
    }
}

// TAB: MISC
void Menu::RenderMiscTab()
{
    ImGui::Text("Miscellaneous Settings");
    ImGui::Separator();

    if (ImGui::CollapsingHeader("Weapon Modifications", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.2f, 1.0f));
        ImGui::Text("Weapon Speed Enhancements");
        ImGui::PopStyleColor();
        ImGui::TextDisabled("Modify weapon timings for instant actions");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Checkbox("Quick Swap", &Config::WeaponMods::QuickSwap);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
            ImGui::TextUnformatted("Instant weapon switching - removes delay when changing weapons");
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        ImGui::Checkbox("Fast Reload", &Config::WeaponMods::FastReload);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
            ImGui::TextUnformatted("Instant reload - removes reload animation delay");
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        ImGui::Checkbox("Fast Scope (ADS)", &Config::WeaponMods::FastScope);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
            ImGui::TextUnformatted("Instant aim down sights - removes ADS transition delay");
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        ImGui::Checkbox("Fast Zoom", &Config::WeaponMods::FastZoom);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
            ImGui::TextUnformatted("Instant zoom - removes zoom transition delay on scoped weapons");
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        ImGui::Spacing();
        ImGui::Separator();

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
        ImGui::TextWrapped("Warning: These modifications alter weapon timing. Use at your own risk.");
        ImGui::PopStyleColor();

        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 1.0f, 0.5f, 1.0f));
        int activeCount = 0;
        if (Config::WeaponMods::QuickSwap) activeCount++;
        if (Config::WeaponMods::FastReload) activeCount++;
        if (Config::WeaponMods::FastScope) activeCount++;
        if (Config::WeaponMods::FastZoom) activeCount++;

        if (activeCount > 0)
            ImGui::Text("Active Weapon Mods: %d", activeCount);
        else
            ImGui::Text("No weapon mods active");
        ImGui::PopStyleColor();
    }

    ImGui::Spacing();

    if (ImGui::CollapsingHeader("Exploits", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox("No Idle Kick", &Config::Misc::NoIdleKick);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Prevents being kicked for inactivity");

        ImGui::Separator();
        ImGui::Text("Movement:");

        ImGui::Checkbox("Air Control", &Config::Misc::AirControl);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
            ImGui::TextUnformatted("Allows full movement control while falling/jumping. Use WASD to steer in the air.");
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        if (Config::Misc::AirControl)
        {
            ImGui::SliderFloat("Air Control Strength", &Config::Misc::AirControlStrength, 0.1f, 2.0f, "%.1f");
            ImGui::TextDisabled("1.0 = Normal, 2.0 = Double strength");
        }

        ImGui::Checkbox("Walk Underwater", &Config::Misc::WalkUnderwater);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
            ImGui::TextUnformatted("Walk on the seabed instead of swimming. Sets swim depth to 99999 so you never enter swim mode.");
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        {
            const char* wuKeyName = GetKeyName(Config::Misc::WalkUnderwaterKey);
            ImGui::Text("Toggle Key: %s", wuKeyName);

            static bool s_WaitingForWalkUnderwaterKey = false;

            if (!s_WaitingForWalkUnderwaterKey)
            {
                if (ImGui::Button("Change Walk Underwater Key", ImVec2(220, 25)))
                    s_WaitingForWalkUnderwaterKey = true;
            }
            else
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.6f, 0.1f, 1.0f));
                ImGui::Button("Press any key...", ImVec2(220, 25));
                ImGui::PopStyleColor(2);

                for (int vk = 0x01; vk <= 0xFE; vk++)
                {
                    if (vk == VK_ESCAPE || vk == VK_INSERT || vk == VK_F1 || vk == VK_END)
                        continue;

                    if (GetAsyncKeyState(vk) & 0x8000)
                    {
                        Config::Misc::WalkUnderwaterKey = vk;
                        s_WaitingForWalkUnderwaterKey = false;
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        break;
                    }
                }
            }
        }

        ImGui::Spacing();

        ImGui::Checkbox("Ocean Glide", &Config::Misc::OceanGlide);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
            ImGui::TextUnformatted("Boosts swim speed to glide fast across/through water.\n"
                "Does NOT block swim mode - you still swim, just much faster.\n"
                "Adjust the speed multiplier below.");
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        {
            const char* ogKeyName = GetKeyName(Config::Misc::OceanGlideKey);
            ImGui::Text("Toggle Key: %s", ogKeyName);

            static bool s_WaitingForOceanGlideKey = false;

            if (!s_WaitingForOceanGlideKey)
            {
                if (ImGui::Button("Change Ocean Glide Key", ImVec2(220, 25)))
                    s_WaitingForOceanGlideKey = true;
            }
            else
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.6f, 0.1f, 1.0f));
                ImGui::Button("Press any key...", ImVec2(220, 25));
                ImGui::PopStyleColor(2);

                for (int vk = 0x01; vk <= 0xFE; vk++)
                {
                    if (vk == VK_ESCAPE || vk == VK_INSERT || vk == VK_F1 || vk == VK_END)
                        continue;

                    if (GetAsyncKeyState(vk) & 0x8000)
                    {
                        Config::Misc::OceanGlideKey = vk;
                        s_WaitingForOceanGlideKey = false;
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        break;
                    }
                }
            }
        }

        ImGui::Checkbox("No Fog", &Config::Misc::NoFog);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Removes all fog (overworld and underwater)");

        if (ImGui::CollapsingHeader("Lighting", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 0.5f, 1.0f));
            ImGui::Text("Always Day");
            ImGui::PopStyleColor();
            ImGui::TextDisabled("Force daytime lighting");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::Checkbox("Always Day", &Config::Misc::AlwaysDay);
            ImGui::SameLine();
            ImGui::TextDisabled("(?)");
            if (ImGui::IsItemHovered())
            {
                ImGui::BeginTooltip();
                ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
                ImGui::TextUnformatted("Forces the game to always be bright as if it's daytime");
                ImGui::PopTextWrapPos();
                ImGui::EndTooltip();
            }

            ImGui::Spacing();
            ImGui::Separator();

            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
            ImGui::TextWrapped("Note: Brightness changes may take a few seconds to apply");
            ImGui::PopStyleColor();
        }
    }

    ImGui::Spacing();

    if (ImGui::CollapsingHeader("Visual", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Text("Field of View:");
        ImGui::SliderFloat("FOV Changer", &Config::Misc::FovChanger, 10.0f, 500.0f, "%.0f");
        ImGui::TextDisabled("Changes your field of view (default: 90)");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Text("Crosshair:");
        ImGui::Checkbox("Custom Crosshair", &Config::Misc::Crosshair);
        if (Config::Misc::Crosshair)
        {
            ImGui::SliderFloat("Crosshair Size", &Config::Misc::CrosshairSize, 1.0f, 20.0f, "%.0f");
            ImGui::ColorEdit3("Crosshair Color", Config::Misc::CrosshairColor);
        }
    }

    ImGui::Spacing();

    if (ImGui::CollapsingHeader("Other", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox("Stream Proof Mode", &Config::General::StreamProof);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Hides overlay from OBS and streaming software");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Hotkeys:");
        ImGui::BulletText("INSERT - Toggle Menu");
        ImGui::BulletText("F1 - Toggle Debug Info");
        ImGui::BulletText("END - Exit Program");
    }
}

// TAB: CONFIG
void Menu::RenderConfigTab()
{
    static bool firstTime = true;
    if (firstTime)
    {
        RefreshConfigList();
        firstTime = false;
    }

    ImGui::Text("Configuration Manager");
    ImGui::Separator();

    ImGui::Text("Config Name:");
    ImGui::InputText("##ConfigName", m_ConfigNameBuffer, sizeof(m_ConfigNameBuffer));

    if (ImGui::Button("Save Config", ImVec2(200, 30)))
    {
        ConfigManager::Save(std::string(m_ConfigNameBuffer));
        RefreshConfigList();
    }

    ImGui::SameLine();

    if (ImGui::Button("Load Config", ImVec2(200, 30)))
    {
        ConfigManager::Load(std::string(m_ConfigNameBuffer));
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Available Configs:");

    ImGui::BeginChild("ConfigList", ImVec2(0, 200), true);
    {
        if (m_AvailableConfigs.empty())
        {
            ImGui::TextDisabled("No configs found. Create one by typing a name above and clicking 'Save Config'.");
        }
        else
        {
            for (const auto& config : m_AvailableConfigs)
            {
                if (ImGui::Selectable(config.c_str()))
                {
                    strcpy_s(m_ConfigNameBuffer, config.c_str());
                }
            }
        }
    }
    ImGui::EndChild();

    if (ImGui::Button("Refresh List", ImVec2(200, 30)))
    {
        RefreshConfigList();
    }
}

const char* Menu::GetKeyName(int vk)
{
    switch (vk)
    {
    case VK_LBUTTON: return "Left Mouse";
    case VK_RBUTTON: return "Right Mouse";
    case VK_MBUTTON: return "Middle Mouse";
    case VK_XBUTTON1: return "Mouse 4";
    case VK_XBUTTON2: return "Mouse 5";
    case VK_SHIFT: return "Shift";
    case VK_LSHIFT: return "Left Shift";
    case VK_RSHIFT: return "Right Shift";
    case VK_CONTROL: return "Ctrl";
    case VK_LCONTROL: return "Left Ctrl";
    case VK_RCONTROL: return "Right Ctrl";
    case VK_MENU: return "Alt";
    case VK_LMENU: return "Left Alt";
    case VK_RMENU: return "Right Alt";
    case VK_SPACE: return "Space";
    case VK_CAPITAL: return "Caps Lock";
    case VK_TAB: return "Tab";
    case 0x43: return "C";
    case 0x56: return "V";
    case 0x58: return "X";
    case 0x5A: return "Z";
    default:
        if (vk >= 0x30 && vk <= 0x39) // 0-9
        {
            static char numKey[2] = { 0 };
            numKey[0] = (char)vk;
            return numKey;
        }
        if (vk >= 0x41 && vk <= 0x5A) // A-Z
        {
            static char alphaKey[2] = { 0 };
            alphaKey[0] = (char)vk;
            return alphaKey;
        }
        if (vk >= VK_F1 && vk <= VK_F12) // F1-F12
        {
            static char fKey[4] = { 0 };
            snprintf(fKey, sizeof(fKey), "F%d", vk - VK_F1 + 1);
            return fKey;
        }
        return "Unknown";
    }
}

void Menu::RefreshConfigList()
{
    m_AvailableConfigs.clear();

    std::filesystem::create_directory("configs");

    for (const auto& entry : std::filesystem::directory_iterator("configs"))
    {
        if (entry.path().extension() == ".cfg")
        {
            m_AvailableConfigs.push_back(entry.path().stem().string());
        }
    }
}
