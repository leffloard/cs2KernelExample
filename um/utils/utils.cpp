#include "utils.h"

bool driver::attach_to_process(HANDLE driver_handle, const DWORD pid) {
    Request r;
    r.process_id = reinterpret_cast<HANDLE>(pid);
    return DeviceIoControl(driver_handle, codes::attach, &r, sizeof(r), &r, sizeof(r), nullptr, nullptr);
}

