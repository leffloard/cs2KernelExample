#include "bhop.h"
#include "../memory/memory.h" // driver üzerinden read/write varsa
#include "../cheats/esp.h" // esp::driver_handle, esp::pID gibi değişkenlere erişim
#include "../utils/utils.h"


void bhop::loop() {
    if (const std::uintptr_t client = get_module_base(esp::pID, L"client.dll"); client != 0) {
        std::cout << "Client found.\n";

        while (true) {
            if (GetAsyncKeyState(VK_END))
                break;
            const auto local_player_pawn = driver::read_memory<std::uintptr_t>(esp::driver_handle, client +
                client_dll::dwLocalPlayerPawn);
            if (local_player_pawn == 0)
                continue;

            const auto flags = driver::read_memory<std::uint32_t>(esp::driver_handle, local_player_pawn + C_BaseEntity::m_fFlags);

            const bool in_air = flags & (1 << 0);
            const bool space_pressed = GetAsyncKeyState(VK_SPACE);
            const auto force_jump = driver::read_memory<DWORD>(esp::driver_handle, jump);

            if (space_pressed && in_air) {
                Sleep(1);
                driver::write_memory(esp::driver_handle, client + jump, 65537);
            }
            else if (space_pressed && !in_air) {
                driver::write_memory(esp::driver_handle, client + jump, 256);
            }
            else if (!space_pressed && jump == 65537) {
                driver::write_memory(esp::driver_handle, client + jump, 256);
            }
            Sleep(1);
        }

    }
}