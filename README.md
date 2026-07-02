# cs2KernelExample

## Overview

This repository demonstrates a Windows kernel-mode to user-mode memory access pattern. The kernel driver (`km`) exposes a buffered device interface and a minimal IOCTL set for attaching to a target process, reading remote memory, and writing remote memory. The user-mode client (`um`) consumes that driver to attach to a CS2 process, render a Direct3D9 overlay, and execute basic automation routines.

## Architecture

- `km/`: kernel-mode driver source.
- `um/`: user-mode application source.
- `um/Source/`: application entry point and shared headers.
- `um/renderer/`: Direct3D9 overlay creation and rendering utilities.
- `um/cheats/`: ESP and bunnyhop logic.
- `um/utils/`: process enumeration, module base lookup, and driver communication helpers.
- `um/Source/offsets.hpp` and `um/Source/client_dll.hpp`: CS2 memory offsets and game schema definitions.

## Kernel Driver (`km`)

### `km/Source/main.cpp`

The kernel driver creates a device object, exposes a symbolic link, and implements a small set of operations:

- `DriverEntry()` and `driver_main()` initialize the driver and create the device.
- `IoCreateDevice` creates `\\Device\\SexyDriver`.
- `IoCreateSymbolicLink` exposes `\\DosDevices\\SexyDriver` to user mode.
- `DO_BUFFERED_IO` is enabled so IOCTL payloads use buffered I/O.
- `driver_object->MajorFunction` handlers are registered for `IRP_MJ_CREATE`, `IRP_MJ_CLOSE`, and `IRP_MJ_DEVICE_CONTROL`.

### IOCTL Interface

The driver defines three main control codes:

- `attach`: `FILE_DEVICE_UNKNOWN`, 0x696, `METHOD_BUFFERED`
- `read`: `FILE_DEVICE_UNKNOWN`, 0x697, `METHOD_BUFFERED`
- `write`: `FILE_DEVICE_UNKNOWN`, 0x698, `METHOD_BUFFERED`

### Shared Request Structure

The `driver::Request` structure is shared between user mode and kernel mode:

- `HANDLE process_id`: target process ID.
- `PVOID target`: target address in the remote process.
- `PVOID buffer`: local buffer pointer.
- `SIZE_T size`: number of bytes to copy.
- `SIZE_T return_size`: number of bytes copied.

### `device_control()` Behavior

- `attach` resolves a `PEPROCESS` with `PsLookupProcessByProcessId` and stores it in a static `target_process` variable.
- `read` uses `MmCopyVirtualMemory` to copy data from the target process into the driver's process.
- `write` uses `MmCopyVirtualMemory` to copy data from the driver's process into the target process.
- Both operations use `KernelMode` for access.

### Technical Observations

- The driver only supports a single attached target process at a time.
- Input validation is minimal; the request pointer is only checked for null.
- Every IRP is completed with `IoCompleteRequest`.

## User-Mode Client (`um`)

### `um/Source/main.cpp`

The user-mode client coordinates driver attachment, overlay initialization, and worker threads:

- Opens a console and redirects `stdout`, `stdin`, and `stderr`.
- Opens `\\.\\SexyDriver` with `CreateFileW`.
- Resolves the CS2 process ID using `get_process_id(L"cs2.exe")`.
- Resolves `client.dll` base address with `get_module_base`.
- Sends the target PID to the driver using `driver::attach_to_process`.
- Creates an overlay window via `window::InitWindow`.
- Initializes Direct3D9 rendering with `renderer::init`.
- Starts `esp::loop` and `bhop::loop` on separate threads.
- Exits the render loop when `F9` is pressed.

### `um/utils/utils.h` and `utils.cpp`

Utility code includes:

- `get_process_id`: enumerates processes with `CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, ...)`.
- `get_module_base`: enumerates modules with `CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid)`.
- `driver::attach_to_process`: sends the `attach` IOCTL.
- `driver::read_memory` and `driver::write_memory`: templated wrappers around `DeviceIoControl`.

### `um/renderer/renderer.h` and `renderer.cpp`

The rendering module is a lightweight Direct3D9 overlay:

- `InitWindow` registers a class and creates a layered, transparent, topmost window.
- `SetLayeredWindowAttributes` manages alpha and color-key transparency.
- `renderer::init` creates the Direct3D object, configures `D3DPRESENT_PARAMETERS`, creates the device, and prepares line rendering.
- `renderer::frame` clears the target, issues draw calls, and presents the frame.
- `renderer::draw::line` and `renderer::draw::box` offer primitive drawing routines.
- `renderer::handle_events` pumps the Windows message queue.

### `um/cheats/esp.h` and `esp.cpp`

ESP logic is isolated in a dedicated module:

- Globals include `driver_handle`, `modBase`, `pID`, `entities`, `entities_mutex`, and `viewMatrix vm`.
- `esp::loop` reads `dwEntityList` and resolves entity pointers from process memory.
- It iterates over up to 32 possible entries and resolves controller, pawn, and entity objects.
- Valid entities are collected into a thread-safe vector.
- `esp::render` reads the view matrix and projects world positions to screen space.
- The overlay draws bbox visuals around visible entities.
- `esp::w2s` performs clip-space projection, perspective divide, and viewport mapping.

### `um/cheats/bhop.h` and `bhop.cpp`

Bunnyhop logic is simple and deterministic:

- It resolves `client.dll` base address at runtime.
- Reads the local player pawn from `dwLocalPlayerPawn`.
- Reads local player state from `m_fFlags`.
- Uses `GetAsyncKeyState(VK_SPACE)` to detect jump input.
- Writes jump values into `client + jump` based on the player state.

## Offset and Schema Definitions

DONT FORGET TO UPDATE THE OFFSETS MANUALLY

### `um/Source/offsets.hpp`

- Contains static CS2 offsets for client, engine, input system, matchmaking, and sound system modules.
- Key offsets include `dwEntityList`, `dwLocalPlayerPawn`, `dwViewMatrix`, and `dwViewAngles`.

### `um/Source/client_dll.hpp`

- Generated by `cs2_dumper` and provides game structure offsets for `client.dll`.
- Includes definitions for classes such as `C_BasePlayerPawn`, `C_BaseModelEntity`, and `CCSPlayerController`.

### `um/Source/buttons.hpp`

- Defines offsets for in-game inputs like `attack`, `jump`, `duck`, `forward`, and `back`.

## Build and Run

### Prerequisites

- Windows development environment.
- Visual Studio with C++ desktop development workload.
- Windows Driver Kit (WDK) or equivalent for kernel driver compilation.
- DirectX SDK / D3DX9 libraries available to the build environment.

### Build Steps

1. Open `km/km.vcxproj` in Visual Studio.
2. Build the kernel driver in `Debug` or `Release`.
3. Open `um/um.vcxproj` in Visual Studio.
4. Build the user-mode executable.
5. Ensure the kernel driver is loaded and accessible before launching the user-mode client.

## Known Issues and Gaps

- `um/memory/memory.h` and `um/memory/memory.cpp` are empty and do not contribute functionality.
- `km.inf` contains placeholder values for `ManufacturerName`, `km.DeviceDesc`, and hardware IDs.
- The kernel driver only supports a single attached target process.
- `bhop.cpp` reads `force_jump` but never uses it.
- `esp::loop` and `bhop::loop` use busy loops with `Sleep(10)` / `Sleep(1)`, which can increase CPU usage.
- The renderer currently draws only a single diagnostic line and lacks a full overlay UI.

## Security and Ethics

This project demonstrates raw cross-process memory access between user mode and kernel mode. These techniques are sensitive and should be treated as such: they violate process isolation and can have significant security implications if used outside legal and ethical boundaries.
