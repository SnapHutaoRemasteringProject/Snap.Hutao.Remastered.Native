#pragma once

#include "dllmain.h"
#include "pch.h"

BOOL WriteProcessStringW(HANDLE hProcess, LPCWSTR str, LPVOID* ppRemoteMem);

using PatchCallbackFunc = HRESULT(__stdcall*)(hutao::byte* ptr, int size, hutao::GCHandle state);

DLL_EXPORT HRESULT __stdcall MemoryUtilitiesPatch(
    PCWSTR moduleName,
    hutao::uint offset,
    int size,
    PatchCallbackFunc callback,
    hutao::GCHandle state);
