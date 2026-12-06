#pragma once
#include <d3d9.h>
#include <dwmapi.h>
#include <Windows.h>
#include "../imgui/imgui.h"
#include "../imgui/imgui_impl_win32.h"
#include "../imgui/imgui_impl_dx9.h"

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "dwmapi.lib")

class Overlay
{
public:
    Overlay() = default;
    ~Overlay();

    bool Initialize();

    void BeginFrame();
    void EndFrame();
    void RenderESP();

    bool IsRunning() const { return m_Running; }

    ImDrawList* GetDrawList() { return ImGui::GetForegroundDrawList(); }

private:
    bool CreateOverlayWindow();

    bool InitializeDirectX9();

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HWND m_GameWindow = nullptr;
    HWND m_OverlayWindow = nullptr;
    bool m_Running = false;

    IDirect3D9Ex* m_D3D9 = nullptr;
    IDirect3DDevice9Ex* m_Device = nullptr;
    D3DPRESENT_PARAMETERS m_PresentParams = {};

    int m_Width = 0;
    int m_Height = 0;
};

inline Overlay* g_Overlay = new Overlay();