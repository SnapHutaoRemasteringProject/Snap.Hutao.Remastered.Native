#include "pch.h"
#include "DllInjectionUtils.h"
#include "StringUtils.h"

#include <shlwapi.h>
#include <tlhelp32.h>

#pragma comment(lib, "Shlwapi.lib")

namespace
{
    struct MainWindowSearch
    {
        HWND hWnd;
        DWORD processId;
    };

    BOOL CALLBACK FindMainWindowCallback(HWND hWnd, LPARAM lParam)
    {
        auto* search = reinterpret_cast<MainWindowSearch*>(lParam);

        DWORD processId = 0;
        GetWindowThreadProcessId(hWnd, &processId);

        if (processId != search->processId || GetWindow(hWnd, GW_OWNER) != nullptr || !IsWindowVisible(hWnd))
        {
            return TRUE;
        }

        search->hWnd = hWnd;
        return FALSE;
    }

    HWND WaitForMainWindow(DWORD processId)
    {
        for (;;)
        {
            MainWindowSearch search{ nullptr, processId };
            EnumWindows(&FindMainWindowCallback, reinterpret_cast<LPARAM>(&search));

            if (search.hWnd)
            {
                return search.hWnd;
            }

            Sleep(50);
        }
    }

    HRESULT WaitResultToHResult(DWORD waitResult)
    {
        switch (waitResult)
        {
        case WAIT_OBJECT_0:
            return S_OK;
        case WAIT_FAILED:
            return HRESULT_FROM_WIN32(GetLastError());
        case WAIT_ABANDONED:
            return HRESULT_FROM_WIN32(ERROR_ABANDONED_WAIT_0);
        case WAIT_TIMEOUT:
            return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
        default:
            return E_UNEXPECTED;
        }
    }

    HRESULT InjectUsingHookCore(PCWSTR dllPath, PCWSTR functionName, int processId, bool callExport)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, dllPath, "The argument 'dllPath' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, functionName, "The argument 'functionName' must not be null.");
        RETURN_HR_IF_MSG(E_INVALIDARG, processId == 0, "The argument 'processId' must not be '0'.");

        wil::unique_hmodule library(LoadLibraryExW(dllPath, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH));
        RETURN_LAST_ERROR_IF_MSG(!library, "Failed to load dll at '%ls'.", dllPath);

        LPCSTR ansiFunctionName = GetAnsiFunctionName(functionName);
        RETURN_LAST_ERROR_IF_MSG(!ansiFunctionName, "Failed to convert functionName to PCSTR.");
        auto freeName = wil::scope_exit([&]
        {
            if ((DWORD_PTR)ansiFunctionName > 0xFFFF)
            {
                FreeConvertedString(const_cast<LPSTR>(ansiFunctionName));
            }
        });

        HOOKPROC hookProc = nullptr;
        if (callExport)
        {
            auto getWindowsHook = reinterpret_cast<HRESULT(__stdcall*)(HOOKPROC*)>(
                GetProcAddress(library.get(), ansiFunctionName));
            RETURN_LAST_ERROR_IF_MSG(!getWindowsHook, "Failed to get target function from dll's EAT.");

            const HRESULT hr = getWindowsHook(&hookProc);
            RETURN_IF_FAILED_MSG(hr, "Failed to get hook procedure from dll function.");
        }
        else
        {
            hookProc = reinterpret_cast<HOOKPROC>(GetProcAddress(library.get(), ansiFunctionName));
            RETURN_LAST_ERROR_IF_MSG(!hookProc, "Failed to get hook procedure from dll's EAT.");
        }

        RETURN_HR_IF_MSG(E_POINTER, !hookProc, "The hook proc is null.");

        const HWND hWnd = WaitForMainWindow(static_cast<DWORD>(processId));
        const DWORD threadId = GetWindowThreadProcessId(hWnd, nullptr);
        RETURN_LAST_ERROR_IF_MSG(!threadId, "Failed to get thread id of main window: 0x%p.", hWnd);

        HHOOK hook = SetWindowsHookExW(WH_GETMESSAGE, hookProc, library.get(), threadId);
        if (!hook)
        {
            const DWORD error = GetLastError();
            if (error)
            {
                RETURN_WIN32_MSG(error, "Failed to set windows hook, HWND: 0x%p, ThreadId: %d.", hWnd, threadId);
            }

            RETURN_HR_MSG(E_FAIL, "Failed to set windows hook, result is null.");
        }

        RETURN_LAST_ERROR_IF_MSG(!PostThreadMessageW(threadId, WM_NULL, 0, 0), "Failed to post thread message.");
        return S_OK;
    }

    HRESULT InjectUsingRemoteThreadCore(PCWSTR dllPath, int processId)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, dllPath, "The argument 'dllPath' must not be null.");
        RETURN_HR_IF_MSG(E_INVALIDARG, processId == 0, "The argument 'processId' must not be '0'.");

        wil::unique_handle process(OpenProcess(PROCESS_ALL_ACCESS, FALSE, static_cast<DWORD>(processId)));
        RETURN_LAST_ERROR_IF_MSG(!process, "Failed to open process %d.", processId);

        const SIZE_T size = (wcslen(dllPath) + 1) * sizeof(WCHAR);
        LPVOID remotePath = VirtualAllocEx(process.get(), nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        RETURN_LAST_ERROR_IF_MSG(!remotePath, "Failed to allocate memory in remote process.");
        auto freePath = wil::scope_exit([&]
        {
            VirtualFreeEx(process.get(), remotePath, 0, MEM_RELEASE);
        });

        RETURN_IF_WIN32_BOOL_FALSE_MSG(
            WriteProcessMemory(process.get(), remotePath, dllPath, size, nullptr),
            "Failed to write memory in remote process.");

        HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
        RETURN_LAST_ERROR_IF_MSG(!kernel32, "Failed to get handle of kernel32.dll.");

        const auto loadLibraryW = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(kernel32, "LoadLibraryW"));
        RETURN_LAST_ERROR_IF_MSG(!loadLibraryW, "Failed to get address of LoadLibraryW.");

        wil::unique_handle thread(CreateRemoteThread(process.get(), nullptr, 0, loadLibraryW, remotePath, 0, nullptr));
        RETURN_LAST_ERROR_IF_MSG(!thread, "Failed to create remote thread for loading dll.");

        const DWORD waitResult = WaitForSingleObject(thread.get(), INFINITE);
        RETURN_IF_FAILED_MSG(WaitResultToHResult(waitResult), "Failed waiting for loading dll.");
        return S_OK;
    }

    HRESULT InjectUsingRemoteThreadWithFunctionCore(PCWSTR dllPath, PCWSTR functionName, int processId)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, dllPath, "The argument 'dllPath' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, functionName, "The argument 'functionName' must not be null.");
        RETURN_HR_IF_MSG(E_INVALIDARG, processId == 0, "The argument 'processId' must not be '0'.");

        wil::unique_handle process(OpenProcess(PROCESS_ALL_ACCESS, FALSE, static_cast<DWORD>(processId)));
        RETURN_LAST_ERROR_IF_MSG(!process, "Failed to open process %d.", processId);

        const SIZE_T size = (wcslen(dllPath) + 1) * sizeof(WCHAR);
        LPVOID remotePath = VirtualAllocEx(process.get(), nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        RETURN_LAST_ERROR_IF_MSG(!remotePath, "Failed to allocate memory in remote process.");
        auto freePath = wil::scope_exit([&]
        {
            VirtualFreeEx(process.get(), remotePath, 0, MEM_RELEASE);
        });

        RETURN_IF_WIN32_BOOL_FALSE_MSG(
            WriteProcessMemory(process.get(), remotePath, dllPath, size, nullptr),
            "Failed to write memory in remote process.");

        HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
        RETURN_LAST_ERROR_IF_MSG(!kernel32, "Failed to get handle of kernel32.dll.");

        const auto loadLibraryW = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(kernel32, "LoadLibraryW"));
        RETURN_LAST_ERROR_IF_MSG(!loadLibraryW, "Failed to get address of LoadLibraryW.");

        wil::unique_handle loadThread(CreateRemoteThread(process.get(), nullptr, 0, loadLibraryW, remotePath, 0, nullptr));
        RETURN_LAST_ERROR_IF_MSG(!loadThread, "Failed to create remote thread for loading dll.");

        const DWORD waitResult = WaitForSingleObject(loadThread.get(), INFINITE);
        RETURN_IF_FAILED_MSG(WaitResultToHResult(waitResult), "Failed waiting for loading dll.");

        LPCSTR ansiFunctionName = GetAnsiFunctionName(functionName);
        RETURN_LAST_ERROR_IF_MSG(!ansiFunctionName, "Failed to convert functionName to PCSTR.");
        auto freeName = wil::scope_exit([&]
        {
            if ((DWORD_PTR)ansiFunctionName > 0xFFFF)
            {
                FreeConvertedString(const_cast<LPSTR>(ansiFunctionName));
            }
        });

        HANDLE snapshot = INVALID_HANDLE_VALUE;
        for (;;)
        {
            if (snapshot && snapshot != INVALID_HANDLE_VALUE)
            {
                const DWORD lastError = GetLastError();
                CloseHandle(snapshot);
                SetLastError(lastError);
            }

            SetLastError(ERROR_SUCCESS);
            snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, static_cast<DWORD>(processId));
            const DWORD error = GetLastError();
            if (error && error != ERROR_BAD_LENGTH)
            {
                RETURN_WIN32_MSG(error, "Failed to snapshot process modules.");
            }

            if (snapshot && snapshot != INVALID_HANDLE_VALUE)
            {
                break;
            }
        }

        auto closeSnapshot = wil::scope_exit([&]
        {
            if (snapshot && snapshot != INVALID_HANDLE_VALUE)
            {
                CloseHandle(snapshot);
            }
        });

        MODULEENTRY32W moduleEntry{};
        moduleEntry.dwSize = sizeof(moduleEntry);
        const PCWSTR fileName = PathFindFileNameW(dllPath);

        HMODULE remoteModule = nullptr;
        if (Module32FirstW(snapshot, &moduleEntry))
        {
            do
            {
                if (_wcsicmp(moduleEntry.szModule, fileName) == 0)
                {
                    remoteModule = moduleEntry.hModule;
                    break;
                }
            } while (Module32NextW(snapshot, &moduleEntry));
        }

        RETURN_HR_IF_MSG(E_FAIL, !remoteModule, "Failed to find dll '%ls' in remote process.", fileName);

        wil::unique_hmodule localModule(LoadLibraryExW(dllPath, nullptr, 0x9));
        RETURN_LAST_ERROR_IF_MSG(!localModule, "Failed to load dll at '%ls' for EAT lookup.", dllPath);

        const FARPROC localFunction = GetProcAddress(localModule.get(), ansiFunctionName);
        RETURN_LAST_ERROR_IF_MSG(!localFunction, "Failed to get address of function '%hs' from dll's EAT.", ansiFunctionName);

        const auto remoteFunction = reinterpret_cast<LPTHREAD_START_ROUTINE>(
            reinterpret_cast<BYTE*>(remoteModule) +
            (reinterpret_cast<BYTE*>(localFunction) - reinterpret_cast<BYTE*>(localModule.get())));

        wil::unique_handle functionThread(CreateRemoteThread(process.get(), nullptr, 0, remoteFunction, nullptr, 0, nullptr));
        RETURN_LAST_ERROR_IF_MSG(!functionThread, "Failed to create remote thread for function.");
        return S_OK;
    }
}

DLL_EXPORT HRESULT __stdcall DllInjectionUtilitiesInjectUsingWindowsHook(
    LPCWSTR dllPath,
    LPCWSTR functionName,
    int processId)
{
    return InjectUsingHookCore(dllPath, functionName, processId, true);
}

DLL_EXPORT HRESULT __stdcall DllInjectionUtilitiesInjectUsingWindowsHook2(
    LPCWSTR dllPath,
    LPCWSTR functionName,
    int processId)
{
    return InjectUsingHookCore(dllPath, functionName, processId, false);
}

DLL_EXPORT HRESULT __stdcall DllInjectionUtilitiesInjectUsingRemoteThread(LPCWSTR dllPath, int processId)
{
    return InjectUsingRemoteThreadCore(dllPath, processId);
}

DLL_EXPORT HRESULT __stdcall DllInjectionUtilitiesInjectUsingRemoteThreadWithFunction(
    LPCWSTR dllPath,
    LPCWSTR functionName,
    int processId)
{
    return InjectUsingRemoteThreadWithFunctionCore(dllPath, functionName, processId);
}
