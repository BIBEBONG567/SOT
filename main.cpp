// SoT - Poltergeist
// Desarrollado por:  samir3632

#include <iostream>
#include <Windows.h>
#include <thread>
#include <mutex>
#include <chrono>
#include <atomic>
#include "Core/driver.h"
#include "Core/Config.h"
#include "Core/globals.h"
#include "SDK/SDK.h"
#include "Render/Overlay.h"
#include "Core/hookmanager.h"
#include "SDK/gobjects.h"

std::mutex g_ShipListMutex;
std::mutex g_PlayerListMutex;
std::mutex g_ItemListMutex;
std::mutex g_HostileListMutex;

std::atomic<bool> g_Running{ true };

bool InitializeDriver()
{
    std::cout << "========================================" << std::endl;
    std::cout << "  SoT - Poltergeist" << std::endl;
    std::cout << "  Developed by: samir3632" << std::endl;
    std::cout << "========================================" << std::endl << std::endl;

    std::cout << "[+] Searching for driver..." << std::endl;
    if (!driver::find_driver())
    {
        std::cerr << "[!] Error: Driver not found" << std::endl;
        return false;
    }
    std::cout << "[+] Driver found" << std::endl;

    std::cout << "[+] Searching for SoTGame.exe..." << std::endl;
    driver::process_id = driver::get_process_id("SoTGame.exe");
    if (!driver::process_id)
    {
        std::cerr << "[!] Error: Process not found" << std::endl;
        return false;
    }
    std::cout << "[+] Process found (PID: " << driver::process_id << ")" << std::endl;

    std::cout << "[+] Applying CR3 fix..." << std::endl;
    driver::decrypt_cr3();

    std::cout << "[+] Getting base address..." << std::endl;
    uintptr_t baseAddr = driver::get_base_address();
    if (!baseAddr)
    {
        std::cerr << "[!] Error: Could not get base address" << std::endl;
        return false;
    }
    std::cout << "[+] Base Address: 0x" << std::hex << baseAddr << std::dec << std::endl << std::endl;

    return true;
}

void CameraThread()
{
    while (g_Running)
    {
        g_SDK->UpdateCamera();
        std::this_thread::sleep_for(std::chrono::microseconds(2));
    }
}

void DataThread()
{
    using namespace std::chrono;

    while (g_Running)
    {
        auto frameStart = high_resolution_clock::now();

        g_SDK->GetEntitys();

        static auto lastCrewUpdate = high_resolution_clock::now();
        auto nowCrew = high_resolution_clock::now();
        auto elapsedCrew = duration_cast<milliseconds>(nowCrew - lastCrewUpdate);

        if (elapsedCrew.count() > 2000)
        {
            g_SDK->UpdateCrewInfo();
            lastCrewUpdate = nowCrew;
        }

        try
        {
            EPlayerActivityType activity = g_SDK->GetPlayerActivity();
            Cache::IsUsingCannon = (activity == EPlayerActivityType::Cannon);

            if (Cache::IsUsingCannon && Config::ESP::Ships::Enabled)
            {
                g_SDK->CleanupBlacklist();

                SDK::CurrentCannonData cannon = g_SDK->GetCurrentCannon();

                if (cannon.IsValid)
                {
                    Cache::OwnShip = g_SDK->GetOwnShip();
                    std::vector<CannonTargetPoint> tempPoints;

                    int successfulPredictions = 0;
                    int failedPredictions = 0;

                    std::vector<ShipData> shipSnapshot;
                    {
                        std::lock_guard<std::mutex> lock(g_ShipListMutex);
                        shipSnapshot = ShipList;
                    }

                    for (const auto& ship : shipSnapshot)
                    {
                        if (ship.Address == Cache::OwnShip && Cache::OwnShip != 0)
                            continue;

                        if (g_SDK->IsShipBlacklisted(ship.Address))
                            continue;

                        if (ship.Distance > 500.0f)
                            continue;

                        SDK::TargetPrediction pred = g_SDK->CalculateCannonPrediction(ship, cannon);

                        if (!g_SDK->ValidatePredictionResult(pred, ship))
                        {
                            failedPredictions++;

                            if (failedPredictions > 3)
                            {
                                g_SDK->BlacklistShip(ship.Address, 3.0f);
                            }

                            continue;
                        }

                        successfulPredictions++;

                        CannonTargetPoint mastPoint;
                        mastPoint.WorldPosition = pred.MastPosition;
                        mastPoint.SetColor(1.0f, 1.0f, 0.0f, 1.0f);
                        mastPoint.Label = "Mast";
                        mastPoint.Distance = ship.Distance;
                        tempPoints.push_back(mastPoint);

                        CannonTargetPoint hullPoint;
                        hullPoint.WorldPosition = pred.HullPosition;
                        hullPoint.SetColor(1.0f, 0.0f, 0.0f, 1.0f);
                        hullPoint.Label = "Hull";
                        hullPoint.Distance = ship.Distance;
                        tempPoints.push_back(hullPoint);

                        int holeIndex = 1;
                        for (const auto& holePos : pred.HolePositions)
                        {
                            CannonTargetPoint holePoint;
                            holePoint.WorldPosition = holePos;
                            holePoint.SetColor(1.0f, 0.65f, 0.0f, 1.0f);
                            holePoint.Label = "Hole " + std::to_string(holeIndex);
                            holePoint.Distance = ship.Distance;
                            tempPoints.push_back(holePoint);
                            holeIndex++;
                        }
                    }

                    if (successfulPredictions > 0)
                    {
                        g_SDK->m_CannonCache.ConsecutiveFailures = 0;
                        g_SDK->m_CannonCache.LastSuccessfulPrediction = std::chrono::steady_clock::now();
                    }
                    else if (failedPredictions > 0)
                    {
                        g_SDK->m_CannonCache.ConsecutiveFailures++;

                        if (g_SDK->m_CannonCache.ConsecutiveFailures > 10)
                        {
                            std::cout << "[CannonPrediction] Too many consecutive failures - resetting cache" << std::endl;
                            g_SDK->ResetCannonPredictionCache();
                        }
                    }

                    Cache::CannonPredictionPoints = std::move(tempPoints);
                }
                else
                {
                    Cache::CannonPredictionPoints.clear();
                }
            }
            else
            {
                Cache::CannonPredictionPoints.clear();

                if (!Cache::IsUsingCannon)
                {
                    g_SDK->m_CannonCache.IsCannonValid = false;
                }
            }
        }
        catch (...)
        {
            Cache::CannonPredictionPoints.clear();
            g_SDK->ResetCannonPredictionCache();
            std::cout << "[CannonPrediction] Exception caught - cache reset" << std::endl;
        }

        auto frameEnd = high_resolution_clock::now();
        auto elapsed = duration_cast<milliseconds>(frameEnd - frameStart);

        if (elapsed < milliseconds(16))
        {
            std::this_thread::sleep_for(milliseconds(16) - elapsed);
        }
    }
}

int main()
{
    if (!InitializeDriver())
    {
        std::cout << std::endl << "Press ENTER to exit...  ";
        std::cin.get();
        return 1;
    }

    if (!g_SDK->UpdateOffsetsFromSignatures())
    {
        std::cerr << "[!] Error: Could not find offsets via pattern scanning" << std::endl;
        std::cout << std::endl << "Press ENTER to exit... ";
        std::cin.get();
        return 1;
    }

    if (!g_SDK->Initialize())
    {
        std::cerr << "[!] Error initializing SDK" << std::endl;
        std::cout << std::endl << "Press ENTER to exit... ";
        std::cin.get();
        return 1;
    }

    g_SDK->StartAimbotThread();
    g_SDK->StartExploitsThread();

    if (!g_Overlay->Initialize())
    {
        std::cerr << "[!] Error initializing Overlay" << std::endl;
        std::cout << std::endl << "Press ENTER to exit...";
        std::cin.get();
        return 1;
    }

    std::cout << "[+] Everything initialized correctly" << std::endl;
    std::cout << "[INFO] Press HOME to toggle menu" << std::endl;
    std::cout << "[INFO] Press F1 to toggle debug info" << std::endl;
    std::cout << "[INFO] Press F2 to reset ALL caches" << std::endl;
    std::cout << "[INFO] Press F3 to reset cannon prediction cache" << std::endl;
    std::cout << "[INFO] Press END to exit" << std::endl << std::endl;

    std::thread cameraThread(CameraThread);
    std::thread dataThread(DataThread);

    SetThreadPriority(cameraThread.native_handle(), THREAD_PRIORITY_HIGHEST);

    while (g_Overlay->IsRunning())
    {
        if (GetAsyncKeyState(VK_HOME) & 1)
            Config::General::ShowMenu = !Config::General::ShowMenu;

        if (GetAsyncKeyState(VK_F1) & 1)
            Config::General::ShowDebug = !Config::General::ShowDebug;

        if (GetAsyncKeyState(VK_F2) & 1)
        {
            g_SDK->ResetAllCaches();
            std::cout << "[DEBUG] ALL caches reset manually (F2)" << std::endl;
        }

        if (GetAsyncKeyState(Config::Misc::AirFreezeKey) & 1)
            Config::Misc::AirFreeze = !Config::Misc::AirFreeze;

        if (GetAsyncKeyState(VK_F3) & 1)
        {
            g_SDK->ResetCannonPredictionCache();
            std::cout << "[DEBUG] Cannon prediction cache reset manually (F3)" << std::endl;
        }

        if (Config::Misc::WalkUnderwaterKey != 0 && (GetAsyncKeyState(Config::Misc::WalkUnderwaterKey) & 1))
        {
            Config::Misc::WalkUnderwater = !Config::Misc::WalkUnderwater;
        }

        if (Config::Misc::OceanGlideKey != 0 && (GetAsyncKeyState(Config::Misc::OceanGlideKey) & 1))
        {
            Config::Misc::OceanGlide = !Config::Misc::OceanGlide;
        }

        if (GetAsyncKeyState(VK_END) & 1)
            break;

        g_SDK->changeFov(Config::Misc::FovChanger);
        Cache::CameraCache.POV.FOV = Config::Misc::FovChanger;

        g_Overlay->BeginFrame();
        g_Overlay->RenderESP();
        g_Overlay->EndFrame();
    }

    g_Running = false;

    if (cameraThread.joinable())
        cameraThread.join();
    if (dataThread.joinable())
        dataThread.join();

    driver::cleanup();
    delete g_SDK;
    delete g_Overlay;

    std::cout << "[+] Program closed successfully" << std::endl;
    return 0;
}