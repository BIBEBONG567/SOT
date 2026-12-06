#include "Overlay.h"
#include "../Core/Config.h"
#include "../Core/globals.h"
#include "../SDK/sdk.h"
#include "../Render/Menu.h" 
#include <iostream>
#include <mutex> 

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

extern std::mutex g_ShipListMutex;
extern std::mutex g_PlayerListMutex;
extern std::mutex g_ItemListMutex;
extern std::mutex g_HostileListMutex;

// Destructor - Limpiar recursos
Overlay::~Overlay()
{
    if (m_OverlayWindow)
    {
        ImGui_ImplDX9_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }

    if (m_Device) m_Device->Release();
    if (m_D3D9) m_D3D9->Release();

    if (m_OverlayWindow)
    {
        DestroyWindow(m_OverlayWindow);
        UnregisterClassA("PoltergeistOverlay", GetModuleHandle(nullptr));
    }
}

bool Overlay::Initialize()
{
    std::cout << "[+] Inicializando overlay DirectX 9..." << std::endl;

    while (!m_GameWindow)
    {
        m_GameWindow = FindWindowA(nullptr, "Sea of Thieves");
        if (!m_GameWindow)
        {
            std::cout << "[!] Esperando ventana 'Sea of Thieves'..." << std::endl;
            Sleep(1000);
        }
    }

    std::cout << "[+] Ventana del juego encontrada" << std::endl;

    RECT rect;
    GetWindowRect(m_GameWindow, &rect);
    m_Width = rect.right - rect.left;
    m_Height = rect.bottom - rect.top;

    Cache::ScreenWidth = m_Width;
    Cache::ScreenHeight = m_Height;

    std::cout << "[+] Resolución:  " << m_Width << "x" << m_Height << std::endl;

    if (!CreateOverlayWindow())
    {
        std::cerr << "[!] Error al crear ventana overlay" << std::endl;
        return false;
    }

    if (!InitializeDirectX9())
    {
        std::cerr << "[!] Error al inicializar DirectX 9" << std::endl;
        return false;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 5.0f;
    style.FrameRounding = 3.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.1f, 0.1f, 0.1f, 0.9f);

    ImGui_ImplWin32_Init(m_OverlayWindow);
    ImGui_ImplDX9_Init(m_Device);

    m_Running = true;

    std::cout << "[+] Overlay inicializado correctamente" << std::endl;
    return true;
}

bool Overlay::CreateOverlayWindow()
{
    WNDCLASSEXA wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "PoltergeistOverlay";

    if (!RegisterClassExA(&wc))
        return false;

    m_OverlayWindow = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        "PoltergeistOverlay",
        "Poltergeist",
        WS_POPUP,
        0, 0,
        m_Width, m_Height,
        nullptr, nullptr,
        wc.hInstance,
        nullptr
    );

    if (!m_OverlayWindow)
        return false;

    SetLayeredWindowAttributes(m_OverlayWindow, RGB(0, 0, 0), 0, ULW_COLORKEY);
    SetLayeredWindowAttributes(m_OverlayWindow, 0, 255, LWA_ALPHA);

    MARGINS margins = { -1, -1, -1, -1 };
    DwmExtendFrameIntoClientArea(m_OverlayWindow, &margins);

    ShowWindow(m_OverlayWindow, SW_SHOW);
    UpdateWindow(m_OverlayWindow);

    return true;
}

bool Overlay::InitializeDirectX9()
{
    if (FAILED(Direct3DCreate9Ex(D3D_SDK_VERSION, &m_D3D9)))
        return false;

    ZeroMemory(&m_PresentParams, sizeof(m_PresentParams));
    m_PresentParams.Windowed = TRUE;
    m_PresentParams.SwapEffect = D3DSWAPEFFECT_DISCARD;
    m_PresentParams.hDeviceWindow = m_OverlayWindow;
    m_PresentParams.MultiSampleQuality = D3DMULTISAMPLE_NONE;
    m_PresentParams.BackBufferFormat = D3DFMT_A8R8G8B8;
    m_PresentParams.BackBufferWidth = m_Width;
    m_PresentParams.BackBufferHeight = m_Height;

    m_PresentParams.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    m_PresentParams.EnableAutoDepthStencil = TRUE;
    m_PresentParams.AutoDepthStencilFormat = D3DFMT_D16;
    m_PresentParams.FullScreen_RefreshRateInHz = D3DPRESENT_RATE_DEFAULT;

    if (FAILED(m_D3D9->CreateDeviceEx(
        D3DADAPTER_DEFAULT,
        D3DDEVTYPE_HAL,
        m_OverlayWindow,
        D3DCREATE_HARDWARE_VERTEXPROCESSING,
        &m_PresentParams,
        nullptr,
        &m_Device)))
    {
        m_D3D9->Release();
        return false;
    }

    return true;
}

void Overlay::BeginFrame()
{
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);

        if (msg.message == WM_QUIT)
            m_Running = false;
    }

    static bool wasMenuOpen = false;
    bool isMenuOpen = Config::General::ShowMenu;

    if (isMenuOpen != wasMenuOpen)
    {
        LONG exStyle = GetWindowLong(m_OverlayWindow, GWL_EXSTYLE);

        if (isMenuOpen)
        {
            exStyle &= ~WS_EX_TRANSPARENT;
            SetWindowLong(m_OverlayWindow, GWL_EXSTYLE, exStyle);
            SetForegroundWindow(m_OverlayWindow);
        }
        else
        {
            exStyle |= WS_EX_TRANSPARENT;
            SetWindowLong(m_OverlayWindow, GWL_EXSTYLE, exStyle);
        }

        wasMenuOpen = isMenuOpen;
    }

    RECT gameRect;
    if (GetWindowRect(m_GameWindow, &gameRect))
    {
        int newWidth = gameRect.right - gameRect.left;
        int newHeight = gameRect.bottom - gameRect.top;

        if (newWidth != m_Width || newHeight != m_Height)
        {
            m_Width = newWidth;
            m_Height = newHeight;
            Cache::ScreenWidth = m_Width;
            Cache::ScreenHeight = m_Height;

            m_PresentParams.BackBufferWidth = m_Width;
            m_PresentParams.BackBufferHeight = m_Height;

            ImGui_ImplDX9_InvalidateDeviceObjects();
            m_Device->Reset(&m_PresentParams);
            ImGui_ImplDX9_CreateDeviceObjects();
        }

        SetWindowPos(m_OverlayWindow, HWND_TOPMOST,
            gameRect.left, gameRect.top,
            newWidth, newHeight,
            SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
    }

    ImGui_ImplDX9_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

void Overlay::EndFrame()
{
    ImGui::EndFrame();

    m_Device->SetRenderState(D3DRS_ZENABLE, FALSE);
    m_Device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    m_Device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);

    m_Device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_ARGB(0, 0, 0, 0), 1.0f, 0);

    if (m_Device->BeginScene() >= 0)
    {
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        m_Device->EndScene();
    }

    HRESULT result = m_Device->Present(nullptr, nullptr, nullptr, nullptr);

    if (result == D3DERR_DEVICELOST && m_Device->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
    {
        ImGui_ImplDX9_InvalidateDeviceObjects();
        m_Device->Reset(&m_PresentParams);
        ImGui_ImplDX9_CreateDeviceObjects();
    }
}

void DrawBoneLine(ImDrawList* draw, uintptr_t mesh, int bone1, int bone2, ImColor color, float thickness)
{
    Vector2 screenPos1, screenPos2;

    if (g_SDK->GetBoneScreenPosition(mesh, bone1, screenPos1) &&
        g_SDK->GetBoneScreenPosition(mesh, bone2, screenPos2))
    {
        draw->AddLine(
            ImVec2(screenPos1.x, screenPos1.y),
            ImVec2(screenPos2.x, screenPos2.y),
            color,
            thickness
        );
    }
}

void DrawPlayerSkeleton(ImDrawList* draw, uintptr_t mesh, ImColor color, float thickness)
{
    DrawBoneLine(draw, mesh, BoneIndex::Head, BoneIndex::Jaw, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::Jaw, BoneIndex::Neck1, color, thickness);

    DrawBoneLine(draw, mesh, BoneIndex::Neck1, BoneIndex::Neck2, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::Neck2, BoneIndex::Neck3, color, thickness);

    DrawBoneLine(draw, mesh, BoneIndex::Neck3, BoneIndex::RightShoulder, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::Neck3, BoneIndex::LeftShoulder, color, thickness);

    DrawBoneLine(draw, mesh, BoneIndex::RightShoulder, BoneIndex::RightElbow, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::RightElbow, BoneIndex::RightHand, color, thickness);

    DrawBoneLine(draw, mesh, BoneIndex::LeftShoulder, BoneIndex::LeftElbow, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::LeftElbow, BoneIndex::LeftHand, color, thickness);

    DrawBoneLine(draw, mesh, BoneIndex::Neck3, BoneIndex::Spine1, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::Spine1, BoneIndex::Spine2, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::Spine2, BoneIndex::Pelvis, color, thickness);

    DrawBoneLine(draw, mesh, BoneIndex::Pelvis, BoneIndex::RightHip, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::Pelvis, BoneIndex::LeftHip, color, thickness);

    DrawBoneLine(draw, mesh, BoneIndex::RightHip, BoneIndex::RightKnee, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::RightKnee, BoneIndex::RightFoot, color, thickness);

    DrawBoneLine(draw, mesh, BoneIndex::LeftHip, BoneIndex::LeftKnee, color, thickness);
    DrawBoneLine(draw, mesh, BoneIndex::LeftKnee, BoneIndex::LeftFoot, color, thickness);
}

// Draw all the bones

/*void DebugDrawAllBones(ImDrawList* draw, uintptr_t mesh, ImColor color)
{
    // Dibujar los primeros 100 huesos con su índice
    for (int i = 0; i < 200; i++)
    {
        Vector2 screenPos;
        if (g_SDK->GetBoneScreenPosition(mesh, i, screenPos))
        {
            // Dibujar punto
            draw->AddCircleFilled(ImVec2(screenPos.x, screenPos.y), 3.0f, color);

            // Dibujar número del hueso
            char buf[8];
            sprintf_s(buf, "%d", i);
            draw->AddText(ImVec2(screenPos.x + 5, screenPos.y), ImColor(255, 255, 0), buf);
        }
    }
}*/


void Overlay::RenderESP()
{
    g_Menu->Render();

    if (!Config::ESP::MasterEnabled)
    {
        if (Config::General::ShowDebug)
        {
            ImGui::SetNextWindowPos(ImVec2(10, 10));
            ImGui::Begin("Info", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);
            ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "ESP DISABLED");
            ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
            ImGui::End();
        }
        return;
    }

    if (Config::Misc::Crosshair)
    {
        ImDrawList* draw = GetDrawList();
        float centerX = Cache::ScreenWidth / 2.0f;
        float centerY = Cache::ScreenHeight / 2.0f;
        float size = Config::Misc::CrosshairSize;

        ImColor crosshairColor = ImColor(
            (int)(Config::Misc::CrosshairColor[0] * 255),
            (int)(Config::Misc::CrosshairColor[1] * 255),
            (int)(Config::Misc::CrosshairColor[2] * 255)
        );

        draw->AddLine(ImVec2(centerX - size, centerY), ImVec2(centerX + size, centerY), crosshairColor, 2.0f);
        draw->AddLine(ImVec2(centerX, centerY - size), ImVec2(centerX, centerY + size), crosshairColor, 2.0f);
    }

    if (Config::Aimbot::Enabled && Config::Aimbot::DrawFOV)
    {
        ImDrawList* draw = GetDrawList();
        float centerX = Cache::ScreenWidth / 2.0f;
        float centerY = Cache::ScreenHeight / 2.0f;

        ImColor fovColor = ImColor(
            (int)(Config::Aimbot::FOVColor[0] * 255),
            (int)(Config::Aimbot::FOVColor[1] * 255),
            (int)(Config::Aimbot::FOVColor[2] * 255),
            150
        );

        draw->AddCircle(ImVec2(centerX, centerY), Config::Aimbot::FOV, fovColor, 64, 1.5f);
    }

    if (Config::SilentAim::Enabled && Config::SilentAim::DrawFOV)
    {
        ImDrawList* draw = GetDrawList();
        float centerX = Cache::ScreenWidth / 2.0f;
        float centerY = Cache::ScreenHeight / 2.0f;

        ImColor silentFovColor = ImColor(
            (int)(Config::SilentAim::FOVColor[0] * 255),
            (int)(Config::SilentAim::FOVColor[1] * 255),
            (int)(Config::SilentAim::FOVColor[2] * 255),
            120
        );

        // The FOV value is in degrees, convert to screen pixels
        // Using a rough approximation: screen_radius = tan(fov_deg * PI / 180) * screenCenterX / tan(camera_fov/2)
        float camFov = Cache::CameraCache.POV.FOV;
        if (camFov < 1.0f) camFov = 90.0f;
        float fovRadius = tanf(Config::SilentAim::FOV * M_PI / 180.0f) * centerX / tanf(camFov * M_PI / 360.0f);

        if (fovRadius > centerX * 2.0f) fovRadius = centerX * 2.0f;
        if (fovRadius < 5.0f) fovRadius = 5.0f;

        draw->AddCircle(ImVec2(centerX, centerY), fovRadius, silentFovColor, 64, 1.5f);
    }

    ImDrawList* draw = GetDrawList();

    if (Config::ESP::Ships::Enabled)
    {
        std::lock_guard<std::mutex> lock(g_ShipListMutex);

        for (const auto& ship : ShipList)
        {
            Vector2 screenPos;
            if (!g_SDK->WorldToScreen(ship.Location, screenPos))
                continue;

            float yOffset = 0.0f;

            ImColor textColor = ImColor(
                (int)(Config::ESP::Ships::Color[0] * 255),
                (int)(Config::ESP::Ships::Color[1] * 255),
                (int)(Config::ESP::Ships::Color[2] * 255)
            );

            if (Config::ESP::Ships::ShowName)
            {
                std::string shipText = ship.Name;

                if (Config::ESP::Ships::ShowDistance)
                    shipText += " [" + std::to_string((int)ship.Distance) + "m]";

                draw->AddText(
                    ImVec2(screenPos.x + 1, screenPos.y + 1),
                    ImColor(0, 0, 0, 200),
                    shipText.c_str()
                );

                draw->AddText(
                    ImVec2(screenPos.x, screenPos.y),
                    textColor,
                    shipText.c_str()
                );

                yOffset += ImGui::GetFontSize();
            }

            if (Config::General::ShowDebug && ship.Name != "Far Ship")
            {
                ShipVelocityData velocity = g_SDK->GetShipVelocity(ship.Address);

                if (velocity.IsValid)
                {
                    float speedMS = sqrtf(
                        velocity.LinearVelocity.x * velocity.LinearVelocity.x +
                        velocity.LinearVelocity.y * velocity.LinearVelocity.y
                    ) / 100.0f;

                    char velText[64];
                    sprintf_s(velText, "Speed: %.1f m/s", speedMS);

                    draw->AddText(
                        ImVec2(screenPos.x, screenPos.y + yOffset),
                        ImColor(0, 255, 255),
                        velText
                    );
                    yOffset += ImGui::GetFontSize();

                    char rotText[64];
                    sprintf_s(rotText, "Rot: %.2f", velocity.AngularVelocity.z);

                    draw->AddText(
                        ImVec2(screenPos.x, screenPos.y + yOffset),
                        ImColor(255, 255, 0),
                        rotText
                    );
                    yOffset += ImGui::GetFontSize();
                }
            }

            ImDrawList* draw = GetDrawList();

            if (Cache::IsUsingCannon && !Cache::CannonPredictionPoints.empty())
            {
                for (auto& point : Cache::CannonPredictionPoints)
                {
                    Vector2 screenPos;
                    if (!g_SDK->WorldToScreen(point.WorldPosition, screenPos))
                    {
                        point.IsVisible = false;
                        continue;
                    }

                    if (screenPos.x < 0 || screenPos.x > Cache::ScreenWidth ||
                        screenPos.y < 0 || screenPos.y > Cache::ScreenHeight)
                    {
                        point.IsVisible = false;
                        continue;
                    }

                    point.IsVisible = true;
                    point.ScreenPosition = screenPos;

                    ImColor pointColor = ImColor(
                        (int)(point.ColorR * 255),
                        (int)(point.ColorG * 255),
                        (int)(point.ColorB * 255),
                        (int)(point.ColorA * 255)
                    );

                    float dotSize = 8.0f;

                    draw->AddCircleFilled(
                        ImVec2(screenPos.x, screenPos.y),
                        dotSize,
                        pointColor
                    );

                    draw->AddCircle(
                        ImVec2(screenPos.x, screenPos.y),
                        dotSize,
                        ImColor(0, 0, 0, 200),
                        16,
                        2.0f
                    );

                    if (Config::General::ShowDebug)
                    {
                        std::string labelText = point.Label + " [" + std::to_string((int)point.Distance) + "m]";
                        ImVec2 textSize = ImGui::CalcTextSize(labelText.c_str());

                        float textX = screenPos.x - (textSize.x / 2.0f);
                        float textY = screenPos.y - dotSize - textSize.y - 2.0f;

                        draw->AddText(
                            ImVec2(textX + 1, textY + 1),
                            ImColor(0, 0, 0, 200),
                            labelText.c_str()
                        );

                        draw->AddText(
                            ImVec2(textX, textY),
                            pointColor,
                            labelText.c_str()
                        );
                    }
                }
            }

            if (Config::ESP::Ships::ShowHoles)
            {
                std::string holesText = "Holes: " + std::to_string(ship.HoleCount);

                draw->AddText(
                    ImVec2(screenPos.x + 1, screenPos.y + yOffset + 1),
                    ImColor(0, 0, 0, 200),
                    holesText.c_str()
                );

                draw->AddText(
                    ImVec2(screenPos.x, screenPos.y + yOffset),
                    ImColor(255, 100, 100),
                    holesText.c_str()
                );

                yOffset += ImGui::GetFontSize();
            }

            if (Config::ESP::Ships::ShowWaterLevel)
            {
                float water = ship.WaterPercent;

                ImColor waterColor;
                if (water < 30.0f)
                    waterColor = ImColor(100, 200, 255);      // azul claro
                else if (water < 60.0f)
                    waterColor = ImColor(255, 200, 100);      // amarillo
                else
                    waterColor = ImColor(255, 80, 80);        // rojo

                std::string waterText =
                    "Water: " + std::to_string((int)water) + "%";

                draw->AddText(
                    ImVec2(screenPos.x + 1, screenPos.y + yOffset + 1),
                    ImColor(0, 0, 0, 200),
                    waterText.c_str()
                );

                draw->AddText(
                    ImVec2(screenPos.x, screenPos.y + yOffset),
                    waterColor,
                    waterText.c_str()
                );

                yOffset += ImGui::GetFontSize();
            }

            if (Config::ESP::Ships::ShowHoles && !ship.HoleZones.empty())
            {
                for (const HoleZoneData& hole : ship.HoleZones)
                {
                    Vector2 holeScreen;

                    if (!g_SDK->WorldToScreen(hole.Location, holeScreen))
                        continue;

                    if (holeScreen.x < 0 || holeScreen.x > Cache::ScreenWidth ||
                        holeScreen.y < 0 || holeScreen.y > Cache::ScreenHeight)
                        continue;

                    // Determinar tamaño según daño
                    float size;
                    switch (hole.DamageLevel)
                    {
                    case 1: size = 6.0f;  break;
                    case 2: size = 8.0f;  break;
                    case 3: size = 10.0f; break;
                    default: size = 5.0f; break;
                    }

                    ImColor holeColor;
                    switch (hole.DamageLevel)
                    {
                    case 1: holeColor = ImColor(255, 200, 100, 255); break;  // Amarillo
                    case 2: holeColor = ImColor(255, 140, 50, 255);  break;  // Naranja
                    case 3: holeColor = ImColor(255, 50, 50, 255);   break;  // Rojo
                    default: holeColor = ImColor(255, 255, 255, 255); break;
                    }

                    float offset = size;

                    draw->AddLine(
                        ImVec2(holeScreen.x - offset, holeScreen.y - offset),
                        ImVec2(holeScreen.x + offset, holeScreen.y + offset),
                        holeColor,
                        2.5f
                    );

                    draw->AddLine(
                        ImVec2(holeScreen.x + offset, holeScreen.y - offset),
                        ImVec2(holeScreen.x - offset, holeScreen.y + offset),
                        holeColor,
                        2.5f
                    );

                    draw->AddCircle(
                        ImVec2(holeScreen.x, holeScreen.y),
                        offset + 2.0f,
                        holeColor,
                        16,
                        1.5f
                    );
                }
            }
        }
    }


    if (Config::ESP::Players::Enabled && Config::ESP::MasterEnabled)
    {
        std::lock_guard<std::mutex> lock(g_PlayerListMutex);

        for (const auto& player : PlayerList)
        {
            if (Config::ESP::Players::IgnoreTeammates && player.IsCrewmate)
                continue;

            FVector feetPos = FVector(player.Location.x, player.Location.y, player.Location.z - 100.0f);
            Vector2 feetScreen;
            if (!g_SDK->WorldToScreen(feetPos, feetScreen))
                continue;

            FVector headPos = FVector(player.Location.x, player.Location.y, player.Location.z + 100.0f);
            Vector2 headScreen;
            if (!g_SDK->WorldToScreen(headPos, headScreen))
                continue;

            float boxHeight = feetScreen.y - headScreen.y;
            if (boxHeight < 10.0f)
                continue;

            float boxWidth = boxHeight * 0.45f;

            Vector2 centerScreen;
            if (!g_SDK->WorldToScreen(player.Location, centerScreen))
                continue;

            float boxLeft = centerScreen.x - (boxWidth / 2.0f);
            float boxRight = centerScreen.x + (boxWidth / 2.0f);
            float boxTop = headScreen.y;
            float boxBottom = feetScreen.y;

            ImColor boxColor = ImColor(
                (int)(Config::ESP::Players::BoxColor[0] * 255),
                (int)(Config::ESP::Players::BoxColor[1] * 255),
                (int)(Config::ESP::Players::BoxColor[2] * 255)
            );

            ImColor textColor = ImColor(
                (int)(Config::ESP::Players::TextColor[0] * 255),
                (int)(Config::ESP::Players::TextColor[1] * 255),
                (int)(Config::ESP::Players::TextColor[2] * 255)
            );

            if (Config::ESP::Players::ShowBox)
            {
                float cornerLength = boxWidth / 3.0f;

                draw->AddLine(ImVec2(boxLeft, boxTop), ImVec2(boxLeft + cornerLength, boxTop), boxColor, 2.0f);
                draw->AddLine(ImVec2(boxLeft, boxTop), ImVec2(boxLeft, boxTop + cornerLength), boxColor, 2.0f);

                draw->AddLine(ImVec2(boxRight, boxTop), ImVec2(boxRight - cornerLength, boxTop), boxColor, 2.0f);
                draw->AddLine(ImVec2(boxRight, boxTop), ImVec2(boxRight, boxTop + cornerLength), boxColor, 2.0f);

                draw->AddLine(ImVec2(boxLeft, boxBottom), ImVec2(boxLeft + cornerLength, boxBottom), boxColor, 2.0f);
                draw->AddLine(ImVec2(boxLeft, boxBottom), ImVec2(boxLeft, boxBottom - cornerLength), boxColor, 2.0f);

                draw->AddLine(ImVec2(boxRight, boxBottom), ImVec2(boxRight - cornerLength, boxBottom), boxColor, 2.0f);
                draw->AddLine(ImVec2(boxRight, boxBottom), ImVec2(boxRight, boxBottom - cornerLength), boxColor, 2.0f);
            }

            if (Config::ESP::Players::ShowName || Config::ESP::Players::ShowDistance)
            {
                std::string text = "";

                if (Config::ESP::Players::ShowName)
                    text = player.Name;

                if (Config::ESP::Players::ShowDistance)
                {
                    if (!text.empty()) text += " ";
                    text += "(" + std::to_string((int)player.Distance) + "m)";
                }

                ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
                float textX = centerScreen.x - (textSize.x / 2.0f);
                float textY = boxTop - textSize.y - 2.0f;

                draw->AddText(ImVec2(textX + 1, textY + 1), ImColor(0, 0, 0, 200), text.c_str());
                draw->AddText(ImVec2(textX, textY), textColor, text.c_str());
            }

            if (Config::ESP::Players::ShowHealth && player.MaxHealth > 0.0f)
            {
                float healthPercent = (player.Health / player.MaxHealth) * 100.0f;
                if (healthPercent > 100.0f) healthPercent = 100.0f;
                if (healthPercent < 0.0f) healthPercent = 0.0f;

                float barWidth = 3.0f;
                float barX = boxLeft - barWidth - 3.0f;

                draw->AddRectFilled(
                    ImVec2(barX - 1, boxTop - 1),
                    ImVec2(barX + barWidth + 1, boxBottom + 1),
                    ImColor(0, 0, 0, 150)
                );

                int r = (int)((100.0f - healthPercent) * 2.55f);
                int g = (int)(healthPercent * 2.55f);
                if (r > 255) r = 255;
                if (g > 255) g = 255;

                float filledHeight = (boxHeight * healthPercent) / 100.0f;
                draw->AddRectFilled(
                    ImVec2(barX, boxBottom - filledHeight),
                    ImVec2(barX + barWidth, boxBottom),
                    ImColor(r, g, 25, 255)
                );
            }

            if (Config::ESP::Players::ShowSkeleton && player.Mesh)
            {
                ImColor skeletonColor = ImColor(
                    (int)(Config::ESP::Players::SkeletonColor[0] * 255),
                    (int)(Config::ESP::Players::SkeletonColor[1] * 255),
                    (int)(Config::ESP::Players::SkeletonColor[2] * 255)
                );

                DrawPlayerSkeleton(draw, player.Mesh, skeletonColor, Config::ESP::Players::SkeletonThickness);
            }

            if (Config::ESP::Players::ShowLines)
            {
                ImColor lineColor = ImColor(
                    (int)(Config::ESP::Players::LineColor[0] * 255),
                    (int)(Config::ESP::Players::LineColor[1] * 255),
                    (int)(Config::ESP::Players::LineColor[2] * 255)
                );

                draw->AddLine(
                    ImVec2(Cache::ScreenWidth / 2.0f, (float)Cache::ScreenHeight),
                    ImVec2(centerScreen.x, boxBottom),
                    lineColor,
                    1.0f
                );
            }
        }
    }

    if (Config::ESP::Items::Enabled)
    {
        std::lock_guard<std::mutex> lock(g_ItemListMutex);

        for (const auto& item : ItemList)
        {
            Vector2 screenPos;
            if (!g_SDK->WorldToScreen(item.Location, screenPos))
                continue;

            float* colorArray;
            switch (item.Rarity)
            {
            case 0: colorArray = Config::ESP::Items::CommonColor; break;
            case 1: colorArray = Config::ESP::Items::RareColor; break;
            case 2: colorArray = Config::ESP::Items::LegendaryColor; break;
            case 3: colorArray = Config::ESP::Items::MythicalColor; break;
            case 4: colorArray = Config::ESP::Items::SpecialColor; break;
            default: colorArray = Config::ESP::Items::CommonColor; break;
            }

            ImColor textColor = ImColor(
                (int)(colorArray[0] * 255),
                (int)(colorArray[1] * 255),
                (int)(colorArray[2] * 255)
            );

            std::string itemText = "";

            if (Config::ESP::Items::ShowName)
                itemText = item.Name;

            if (Config::ESP::Items::ShowDistance)
            {
                if (!itemText.empty()) itemText += " ";
                itemText += "[" + std::to_string((int)item.Distance) + "m]";
            }

            draw->AddText(ImVec2(screenPos.x + 1, screenPos.y + 1), ImColor(0, 0, 0, 200), itemText.c_str());
            draw->AddText(ImVec2(screenPos.x, screenPos.y), textColor, itemText.c_str());
        }
    }

    if (Config::ESP::Hostiles::Enabled)
    {
        std::lock_guard<std::mutex> lock(g_HostileListMutex);

        for (const auto& hostile : HostileList)
        {
            FVector feetPos = FVector(hostile.Location.x, hostile.Location.y, hostile.Location.z - 50.0f);
            Vector2 feetScreen;
            if (!g_SDK->WorldToScreen(feetPos, feetScreen))
                continue;

            FVector headPos = FVector(hostile.Location.x, hostile.Location.y, hostile.Location.z + 70.0f);
            Vector2 headScreen;
            if (!g_SDK->WorldToScreen(headPos, headScreen))
                continue;

            float boxHeight = feetScreen.y - headScreen.y;
            if (boxHeight < 8.0f)
                continue;

            float boxWidth = boxHeight * 0.5f;

            Vector2 centerScreen;
            if (!g_SDK->WorldToScreen(hostile.Location, centerScreen))
                continue;

            float boxLeft = centerScreen.x - (boxWidth / 2.0f);
            float boxRight = centerScreen.x + (boxWidth / 2.0f);
            float boxTop = headScreen.y;
            float boxBottom = feetScreen.y;

            ImColor boxColor = ImColor(
                (int)(Config::ESP::Hostiles::BoxColor[0] * 255),
                (int)(Config::ESP::Hostiles::BoxColor[1] * 255),
                (int)(Config::ESP::Hostiles::BoxColor[2] * 255)
            );

            ImColor textColor = ImColor(
                (int)(Config::ESP::Hostiles::TextColor[0] * 255),
                (int)(Config::ESP::Hostiles::TextColor[1] * 255),
                (int)(Config::ESP::Hostiles::TextColor[2] * 255)
            );

            if (Config::ESP::Hostiles::ShowBox)
            {
                float cornerLength = boxWidth / 3.0f;

                draw->AddLine(ImVec2(boxLeft, boxTop), ImVec2(boxLeft + cornerLength, boxTop), boxColor, 2.0f);
                draw->AddLine(ImVec2(boxLeft, boxTop), ImVec2(boxLeft, boxTop + cornerLength), boxColor, 2.0f);

                draw->AddLine(ImVec2(boxRight, boxTop), ImVec2(boxRight - cornerLength, boxTop), boxColor, 2.0f);
                draw->AddLine(ImVec2(boxRight, boxTop), ImVec2(boxRight, boxTop + cornerLength), boxColor, 2.0f);

                draw->AddLine(ImVec2(boxLeft, boxBottom), ImVec2(boxLeft + cornerLength, boxBottom), boxColor, 2.0f);
                draw->AddLine(ImVec2(boxLeft, boxBottom), ImVec2(boxLeft, boxBottom - cornerLength), boxColor, 2.0f);

                draw->AddLine(ImVec2(boxRight, boxBottom), ImVec2(boxRight - cornerLength, boxBottom), boxColor, 2.0f);
                draw->AddLine(ImVec2(boxRight, boxBottom), ImVec2(boxRight, boxBottom - cornerLength), boxColor, 2.0f);
            }

            if (Config::ESP::Hostiles::ShowName || Config::ESP::Hostiles::ShowDistance)
            {
                std::string text = "";

                if (Config::ESP::Hostiles::ShowName)
                    text = hostile.Name;

                if (Config::ESP::Hostiles::ShowDistance)
                {
                    if (!text.empty()) text += " ";
                    text += "(" + std::to_string((int)hostile.Distance) + "m)";
                }

                ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
                float textX = centerScreen.x - (textSize.x / 2.0f);
                float textY = boxTop - textSize.y - 2.0f;

                draw->AddText(ImVec2(textX + 1, textY + 1), ImColor(0, 0, 0, 200), text.c_str());
                draw->AddText(ImVec2(textX, textY), textColor, text.c_str());
            }

            if (Config::ESP::Hostiles::ShowHealth && hostile.MaxHealth > 0.0f)
            {
                float healthPercent = (hostile.Health / hostile.MaxHealth) * 100.0f;
                if (healthPercent > 100.0f) healthPercent = 100.0f;
                if (healthPercent < 0.0f) healthPercent = 0.0f;

                float barWidth = 3.0f;
                float barX = boxLeft - barWidth - 3.0f;

                draw->AddRectFilled(
                    ImVec2(barX - 1, boxTop - 1),
                    ImVec2(barX + barWidth + 1, boxBottom + 1),
                    ImColor(0, 0, 0, 150)
                );

                int r = (int)((100.0f - healthPercent) * 2.55f);
                int g = (int)(healthPercent * 2.55f);
                if (r > 255) r = 255;
                if (g > 255) g = 255;

                float filledHeight = (boxHeight * healthPercent) / 100.0f;
                draw->AddRectFilled(
                    ImVec2(barX, boxBottom - filledHeight),
                    ImVec2(barX + barWidth, boxBottom),
                    ImColor(r, g, 25, 255)
                );
            }

            if (Config::ESP::Hostiles::ShowSkeleton && hostile.Mesh)
            {
                ImColor skeletonColor = ImColor(
                    (int)(Config::ESP::Hostiles::SkeletonColor[0] * 255),
                    (int)(Config::ESP::Hostiles::SkeletonColor[1] * 255),
                    (int)(Config::ESP::Hostiles::SkeletonColor[2] * 255)
                );

                DrawPlayerSkeleton(draw, hostile.Mesh, skeletonColor, Config::ESP::Hostiles::SkeletonThickness);
            }

            if (Config::ESP::Hostiles::ShowLines)
            {
                ImColor lineColor = ImColor(
                    (int)(Config::ESP::Hostiles::LineColor[0] * 255),
                    (int)(Config::ESP::Hostiles::LineColor[1] * 255),
                    (int)(Config::ESP::Hostiles::LineColor[2] * 255)
                );

                draw->AddLine(
                    ImVec2(Cache::ScreenWidth / 2.0f, (float)Cache::ScreenHeight),
                    ImVec2(centerScreen.x, boxBottom),
                    lineColor,
                    1.0f
                );
            }
        }
    }

    {
        bool showWU = Config::Misc::WalkUnderwater;
        bool showOG = Config::Misc::OceanGlide;

        if (showWU || showOG)
        {
            float posY = (float)Cache::ScreenHeight - 60.0f;
            ImGui::SetNextWindowPos(ImVec2(10.0f, posY), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.0f);
            ImGui::Begin("##StatusIndicators", nullptr,
                ImGuiWindowFlags_NoTitleBar |
                ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoBringToFrontOnFocus |
                ImGuiWindowFlags_AlwaysAutoResize
            );

            ImGui::SetWindowFontScale(1.4f);

            if (showWU)
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "Walk Underwater");

            if (showOG)
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "Ocean Glide");

            ImGui::SetWindowFontScale(1.0f);
            ImGui::End();
        }
    }

    // DEBUG
    if (Config::General::ShowDebug)
    {
        ImGui::SetNextWindowPos(ImVec2(10, 10));
        ImGui::Begin("Info", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);

        ImGui::TextColored(ImVec4(0, 1, 0, 1), "SoT - Poltergeist");
        ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);

        {
            std::lock_guard<std::mutex> lock(g_ShipListMutex);
            ImGui::Text("Ships:  %d", (int)ShipList.size());
        }
        {
            std::lock_guard<std::mutex> lock(g_PlayerListMutex);
            ImGui::Text("Players: %d", (int)PlayerList.size());
        }
        {
            std::lock_guard<std::mutex> lock(g_ItemListMutex);
            ImGui::Text("Items: %d", (int)ItemList.size());
        }
        {
            std::lock_guard<std::mutex> lock(g_HostileListMutex);
            ImGui::Text("Hostiles: %d", (int)HostileList.size());
        }

        ImGui::End();
    }
}

LRESULT CALLBACK Overlay::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}