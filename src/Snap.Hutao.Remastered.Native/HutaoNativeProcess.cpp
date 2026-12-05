#include "pch.h"
#include "HutaoNativeProcess.h"

namespace hutao
{
    namespace
    {
        struct EnumWindowData
        {
            HWND hWnd;
            DWORD processId;
        };

        HRESULT ProcessNotStarted()
        {
            return HRESULT_FROM_WIN32(ERROR_INVALID_STATE);
        }
    }

    HutaoNativeProcess::HutaoNativeProcess(HutaoNativeProcessStartInfo info)
    {
        if (info.ApplicationName)
        {
            m_applicationName = info.ApplicationName;
        }

        if (info.CommandLine)
        {
            m_commandLine = info.CommandLine;
        }

        if (info.CurrentDirectory)
        {
            m_currentDirectory = info.CurrentDirectory;
        }

        m_inheritHandles = info.InheritHandles;
        m_creationFlags = static_cast<DWORD>(info.CreationFlags);
    }

    HRESULT __stdcall HutaoNativeProcess::Start()
    {
        RETURN_HR_IF_MSG(ProcessNotStarted(), m_process, "Process already started.");

        STARTUPINFOW startupInfo{};
        startupInfo.cb = sizeof(startupInfo);

        std::wstring commandLine = m_commandLine;
        PROCESS_INFORMATION processInformation{};

        if (!CreateProcessW(
            m_applicationName.c_str(),
            commandLine.data(),
            nullptr,
            nullptr,
            m_inheritHandles,
            m_creationFlags,
            nullptr,
            m_currentDirectory.c_str(),
            &startupInfo,
            &processInformation))
        {
            RETURN_LAST_ERROR_MSG("Failed to create process.");
        }

        m_process.reset(processInformation.hProcess);
        m_thread.reset(processInformation.hThread);
        m_processId = processInformation.dwProcessId;
        m_threadId = processInformation.dwThreadId;

        return S_OK;
    }

    HRESULT __stdcall HutaoNativeProcess::ResumeMainThread()
    {
        RETURN_HR_IF_MSG(ProcessNotStarted(), !m_thread, "Process not started.");
        RETURN_HR_IF_MSG(ProcessNotStarted(), (m_creationFlags & CREATE_SUSPENDED) == 0,
            "Process was not created as suspended.");

        const DWORD suspendCount = ResumeThread(m_thread.get());
        RETURN_LAST_ERROR_IF_MSG(suspendCount == static_cast<DWORD>(-1), "Failed to resume thread.");
        RETURN_HR_IF_MSG(ProcessNotStarted(), suspendCount == 0, "Thread is not suspended.");

        return S_OK;
    }

    HRESULT __stdcall HutaoNativeProcess::WaitForExit()
    {
        RETURN_HR_IF_MSG(ProcessNotStarted(), !m_process, "Process not started.");

        const DWORD waitResult = WaitForSingleObject(m_process.get(), INFINITE);
        switch (waitResult)
        {
        case WAIT_OBJECT_0:
            return S_OK;
        case WAIT_FAILED:
            RETURN_LAST_ERROR_MSG("Process wait failed.");
        case WAIT_ABANDONED:
            RETURN_HR_MSG(HRESULT_FROM_WIN32(ERROR_ABANDONED_WAIT_0), "Process wait abandoned.");
        case WAIT_TIMEOUT:
            RETURN_HR_MSG(HRESULT_FROM_WIN32(ERROR_TIMEOUT), "Process wait timed out.");
        default:
            RETURN_HR_MSG(E_UNEXPECTED, "Unexpected process wait result.");
        }
    }

    HRESULT __stdcall HutaoNativeProcess::Kill()
    {
        RETURN_HR_IF_MSG(ProcessNotStarted(), !m_process, "Process not started.");
        RETURN_LAST_ERROR_IF_MSG(!TerminateProcess(m_process.get(), static_cast<UINT>(-1)), "Failed to terminate process.");
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeProcess::GetId(uint* id)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, id, "The argument 'id' must not be null.");
        RETURN_HR_IF_MSG(ProcessNotStarted(), !m_process, "Process not started.");

        *id = m_processId;
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeProcess::GetProcessHandle(long long* hProcess)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, hProcess, "The argument 'hProcess' must not be null.");
        RETURN_HR_IF_MSG(ProcessNotStarted(), !m_process, "Process not started.");

        *hProcess = reinterpret_cast<long long>(m_process.get());
        return S_OK;
    }

    BOOL CALLBACK HutaoNativeProcess::EnumMainWindow(HWND hWnd, LPARAM lParam)
    {
        auto* data = reinterpret_cast<EnumWindowData*>(lParam);

        DWORD processId = 0;
        GetWindowThreadProcessId(hWnd, &processId);

        if (processId != data->processId || GetWindow(hWnd, GW_OWNER) != nullptr || !IsWindowVisible(hWnd))
        {
            return TRUE;
        }

        data->hWnd = hWnd;
        return FALSE;
    }

    HRESULT __stdcall HutaoNativeProcess::GetMainWindowHandle(long long* hWnd)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, hWnd, "The argument 'hWnd' must not be null.");
        RETURN_HR_IF_MSG(ProcessNotStarted(), !m_process, "Process not started.");

        EnumWindowData data{ nullptr, m_processId };
        EnumWindows(&HutaoNativeProcess::EnumMainWindow, reinterpret_cast<LPARAM>(&data));

        *hWnd = reinterpret_cast<long long>(data.hWnd);
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeProcess::GetExitCodeProcess(BOOL* isRunning, uint* exitCode)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, isRunning, "The argument 'isRunning' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, exitCode, "The argument 'exitCode' must not be null.");
        RETURN_HR_IF_MSG(ProcessNotStarted(), !m_process, "Process not started.");

        DWORD code = 0;
        RETURN_LAST_ERROR_IF_MSG(!::GetExitCodeProcess(m_process.get(), &code), "Failed to get exit code.");

        *isRunning = code == STILL_ACTIVE ? TRUE : FALSE;
        *exitCode = code;
        return S_OK;
    }
}
