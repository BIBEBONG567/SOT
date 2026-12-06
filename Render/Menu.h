#pragma once
#include "../imgui/imgui.h"
#include <string>
#include <vector>


class Menu
{
public:
    Menu() = default;
    ~Menu() = default;

    void Render();

private:
    enum Tab
    {
        TAB_ESP = 0,
        TAB_AIMBOT = 1,
        TAB_MISC = 2,
        TAB_CONFIG = 3
    };

    int m_CurrentTab = TAB_ESP;

    void RenderESPTab();
    void RenderAimbotTab();
    void RenderMiscTab();
    void RenderConfigTab();

    const char* GetKeyName(int vk);

    char m_ConfigNameBuffer[64] = "default";
    std::vector<std::string> m_AvailableConfigs;

    void RefreshConfigList();
};

inline Menu* g_Menu = new Menu();