#include <iostream>

#include <windows.h>
#include <tlhelp32.h>
#include <wchar.h>

#include "client_dll.hpp"
#include "offsets.hpp"
#include "buttons.hpp"

/*
int main()
{
    const DWORD pid = get_process_id(L"cs2.exe");

    if (pid == 0) {
        std::cout << "Failed to find process\n";
        std::cin.get();
        return 1;
    }

    const HANDLE driver = CreateFileW(L"\\\\.\\SexyDriver", GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

    if (driver == INVALID_HANDLE_VALUE) {
        std::cout << "Failed to create driver handle.\n";
        std::cin.get();
        return 1;

    }

    if (driver::attach_to_process(driver, pid) == true) {
        std::cout << "Attachement successful.\n";

        if (const std::uintptr_t client = get_module_base(pid, L"client.dll"); client != 0) {
            std::cout << "Client found.\n";

            while (true) {
                if (GetAsyncKeyState(VK_END))
                    break;
                const auto local_player_pawn = driver::read_memory<std::uintptr_t>(driver, client +
                    client_dll::dwLocalPlayerPawn);
                if (local_player_pawn == 0)
                    continue;

                const auto flags = driver::read_memory<std::uint32_t>(driver, local_player_pawn + C_BaseEntity::m_fFlags);

                const bool in_air = flags & (1 << 0);
                const bool space_pressed = GetAsyncKeyState(VK_SPACE);
                const auto force_jump = driver::read_memory<DWORD>(driver, jump);

                if (space_pressed && in_air) {
                    Sleep(1);
                    driver::write_memory(driver, client + jump, 65537);
                }
                else if (space_pressed && !in_air) {
                    driver::write_memory(driver, client + jump, 256);
                }
                else if (!space_pressed && jump == 65537) {
                    driver::write_memory(driver, client + jump, 256);
                }
                Sleep(1);
            }

        }
    }

    CloseHandle(driver);

    std::cin.get();
    return 0;
}

*/



#include "../renderer/renderer.h"
#include "../cheats/esp.h"
#include "../utils/utils.h"
#include <thread>
#include "../cheats/bhop.h"






int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow)
{
    AllocConsole();
    FILE* fp;
    freopen_s(&fp, "CONOUT$", "w", stdout);
    freopen_s(&fp, "CONIN$", "r", stdin);
    freopen_s(&fp, "CONOUT$", "w", stderr);

    std::cout << "Program başladı." << std::endl;

    const HANDLE driver = CreateFileW(L"\\\\.\\SexyDriver", GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

    if (driver == INVALID_HANDLE_VALUE) {
        std::cout << "Failed to create driver handle.\n";
        std::cin.get();
        return 1;
    }

    esp::pID = get_process_id(L"cs2.exe");
    esp::modBase = get_module_base(esp::pID, L"client.dll");

    if (driver::attach_to_process(driver, esp::pID) == true) {

        esp::driver_handle = driver;

        HWND hwnd = window::InitWindow(hInstance);
        if (!hwnd) return -1;

        if (!renderer::init(hwnd))
        {
            renderer::destroy();
            return -1;
        }

        std::thread read(esp::loop);
        std::thread bhop(bhop::loop); 


        while (!GetAsyncKeyState(VK_F9))
        {
            esp::frame();
        }

        renderer::destroy();
        UnregisterClassW(L"Overlay", hInstance);
    }
    std::cout << "Program kapandı." << std::endl;
    FreeConsole();
    return 0;
}
