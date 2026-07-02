#include "esp.h"
#include "../utils/utils.h"
#include <d3d9.h>
#include <mutex>
#pragma comment(lib, "d3d9.lib")

namespace esp {
    HANDLE driver_handle;
    uintptr_t modBase;
    uintptr_t pID;
    std::vector<uintptr_t> entities;
    std::mutex entities_mutex;
    viewMatrix vm;
}


void esp::loop()
{
    if (!driver_handle) return;

    while (true)
    {
        uintptr_t entity_list = driver::read_memory<uintptr_t>(driver_handle, modBase + client_dll::dwEntityList);
        if (!entity_list) {
            Sleep(100);
            continue;
        }

        std::vector<uintptr_t> buffer;

        for (int i = 1; i < 32; i++) {
            uintptr_t listEntry = driver::read_memory<uintptr_t>(driver_handle, entity_list + ((8 * (i & 0x7ff) >> 9) + 16));
            if (!listEntry) continue;

            uintptr_t entityController = driver::read_memory<uintptr_t>(driver_handle, listEntry + 120 * (i & 0x1ff));
            if (!entityController) continue;

            uintptr_t entityControllerPawn = driver::read_memory<uintptr_t>(driver_handle, entityController + CCSPlayerController::m_hPlayerPawn);
            if (!entityControllerPawn) continue;

            uintptr_t entity = driver::read_memory<uintptr_t>(driver_handle, listEntry + 120 * (entityControllerPawn & 0x1ff));
            if (entity)
                buffer.emplace_back(entity);
        }

        {
            std::lock_guard<std::mutex> lock(entities_mutex);
            entities = std::move(buffer);
        }

        Sleep(10);
    }
}

void esp::frame()
{
    if (!renderer::pDevice) return;

    renderer::pDevice->Clear(0, 0, D3DCLEAR_TARGET, NULL, 1.f, 0);
    renderer::pDevice->BeginScene();

    render();

    renderer::pDevice->EndScene();
    renderer::pDevice->Present(0, 0, 0, 0);
}

void esp::render()
{
    if (!driver_handle) return;

    vm = driver::read_memory<viewMatrix>(driver_handle, modBase + client_dll::dwViewMatrix);

    std::vector<uintptr_t> local_entities;
    {
        std::lock_guard<std::mutex> lock(entities_mutex);
        local_entities = entities;
    }

    for (uintptr_t entity : local_entities)
    {
        vec3 absOrigin = driver::read_memory<vec3>(driver_handle, entity + C_BasePlayerPawn::m_vOldOrigin);
        vec3 eyePos = absOrigin + driver::read_memory<vec3>(driver_handle, entity + C_BaseModelEntity::m_vecViewOffset);

        vec2 head, feet;

        if (w2s(absOrigin, feet, vm.m) && w2s(eyePos, head, vm.m))
        {
            float height = feet.y - head.y;
            float width = height / 2.0f;

            D3DXVECTOR2 topLeft = { head.x - width / 2.0f, head.y };
            D3DXVECTOR2 bottomRight = { head.x + width / 2.0f, feet.y };

            D3DCOLOR red = D3DCOLOR_XRGB(255, 0, 0);
            renderer::draw::box(topLeft, bottomRight, red);
        }


    }
}
bool esp::w2s(const vec3& world, vec2& screen, float m[16])
{
    // 1. World coordinates to clip space
    vec4 clipCoords;
    clipCoords.x = world.x * m[0] + world.y * m[1] + world.z * m[2] + m[3];
    clipCoords.y = world.x * m[4] + world.y * m[5] + world.z * m[6] + m[7];
    clipCoords.z = world.x * m[8] + world.y * m[9] + world.z * m[10] + m[11];
    clipCoords.w = world.x * m[12] + world.y * m[13] + world.z * m[14] + m[15];

    // 2. Check if point is behind the camera
    if (clipCoords.w < 0.1f)
        return false;

    // 3. Perspective division (clip space to NDC)
    vec3 ndc;
    ndc.x = clipCoords.x / clipCoords.w;
    ndc.y = clipCoords.y / clipCoords.w;
    ndc.z = clipCoords.z / clipCoords.w;

    // 4. NDC to screen coordinates
    screen.x = (WINDOW_W / 2.0f * ndc.x) + (WINDOW_W / 2.0f);
    screen.y = -(WINDOW_H / 2.0f * ndc.y) + (WINDOW_H / 2.0f);

    // 5. Check if point is within screen bounds
    if (screen.x < 0 || screen.x > WINDOW_W || screen.y < 0 || screen.y > WINDOW_H)
        return false;

    return true;
}
