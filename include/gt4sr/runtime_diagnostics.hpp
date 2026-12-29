#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace gt4sr::runtime
{
    DWORD WINAPI RuntimeDiagnosticsThread(LPVOID moduleParameter);
}
