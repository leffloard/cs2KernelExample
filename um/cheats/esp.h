#pragma once
#include <vector>

#include "../renderer/renderer.h"
#include "../Source/client_dll.hpp"
#include "../Source/offsets.hpp"
#include "../Source/buttons.hpp"
using namespace cs2_dumper::offsets;
using namespace cs2_dumper::schemas::client_dll;
using namespace cs2_dumper::buttons;

struct viewMatrix
{
	float m[16];
};

namespace esp
{
    extern HANDLE driver_handle;
    extern std::vector<uintptr_t> entities;
    extern viewMatrix vm;
    extern uintptr_t pID;
    extern uintptr_t modBase;

    void frame();
    void loop();
    void render();
    bool w2s(const vec3& world, vec2& screen, float m[16]);
}