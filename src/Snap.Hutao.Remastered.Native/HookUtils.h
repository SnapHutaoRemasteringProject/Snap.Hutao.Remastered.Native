#pragma once

#include "dllmain.h"
#include <Windows.h>

HRESULT InjectUsingHook(LPCWSTR dllPath, LPCWSTR functionName, DWORD threadId, int hookType);