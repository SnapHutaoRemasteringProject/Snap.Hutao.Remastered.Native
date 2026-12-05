#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeProcess : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeProcess>
    {
    public:
        explicit HutaoNativeProcess(HutaoNativeProcessStartInfo info);

        HRESULT __stdcall Start() override;
        HRESULT __stdcall ResumeMainThread() override;
        HRESULT __stdcall WaitForExit() override;
        HRESULT __stdcall Kill() override;
        HRESULT __stdcall GetId(uint* id) override;
        HRESULT __stdcall GetProcessHandle(long long* hProcess) override;
        HRESULT __stdcall GetMainWindowHandle(long long* hWnd) override;
        HRESULT __stdcall GetExitCodeProcess(BOOL* isRunning, uint* exitCode) override;

    private:
        static BOOL CALLBACK EnumMainWindow(HWND hWnd, LPARAM lParam);

        std::wstring m_applicationName;
        std::wstring m_commandLine;
        std::wstring m_currentDirectory;
        BOOL m_inheritHandles{ FALSE };
        DWORD m_creationFlags{ 0 };

        wil::unique_handle m_process;
        wil::unique_handle m_thread;
        DWORD m_processId{ 0 };
        DWORD m_threadId{ 0 };
    };
}
