#include "pch.h"
#include "MemoryUtils.h"

BOOL WriteProcessStringW(HANDLE hProcess, LPCWSTR str, LPVOID* ppRemoteMem)
{
    if (!hProcess || !str || !ppRemoteMem)
    {
        return FALSE;
    }

    const SIZE_T length = (wcslen(str) + 1) * sizeof(WCHAR);
    LPVOID remote = VirtualAllocEx(hProcess, nullptr, length, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote)
    {
        return FALSE;
    }

    SIZE_T written = 0;
    if (!WriteProcessMemory(hProcess, remote, str, length, &written) || written != length)
    {
        VirtualFreeEx(hProcess, remote, 0, MEM_RELEASE);
        return FALSE;
    }

    *ppRemoteMem = remote;
    return TRUE;
}

DLL_EXPORT HRESULT __stdcall MemoryUtilitiesPatch(
    PCWSTR moduleName,
    hutao::uint offset,
    int size,
    PatchCallbackFunc callback,
    hutao::GCHandle state)
{
    RETURN_HR_IF_MSG(E_INVALIDARG, !moduleName || size <= 0 || !callback, "Invalid patch arguments.");

    HMODULE module = GetModuleHandleW(moduleName);
    bool ownsModule = false;
    if (!module)
    {
        module = LoadLibraryW(moduleName);
        RETURN_LAST_ERROR_IF_MSG(!module, "Failed to load module.");
        ownsModule = true;
    }

    auto releaseModule = wil::scope_exit([&]
    {
        if (ownsModule)
        {
            FreeLibrary(module);
        }
    });

    auto* patchAddress = reinterpret_cast<hutao::byte*>(module) + offset;

    DWORD oldProtect = 0;
    RETURN_IF_WIN32_BOOL_FALSE_MSG(
        VirtualProtect(patchAddress, size, PAGE_EXECUTE_READWRITE, &oldProtect),
        "Failed to change memory protection.");

    const HRESULT hr = callback(patchAddress, size, state);

    DWORD restoreProtect = 0;
    VirtualProtect(patchAddress, size, oldProtect, &restoreProtect);
    return hr;
}
