#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeWindowSubclass : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeWindowSubclass,
        IHutaoNativeWindowSubclass2>
    {
    public:
        HutaoNativeWindowSubclass(HWND hWnd, HutaoNativeWindowSubclassCallback callback, GCHandle userData);
        ~HutaoNativeWindowSubclass() override;

        HRESULT __stdcall Attach() override;
        HRESULT __stdcall Detach() override;
        HRESULT __stdcall InitializeTaskbarProgress() override;
        HRESULT __stdcall SetTaskbarProgress(UINT32 flags, ULONGLONG value, ULONGLONG maximum) override;

    private:
        static LRESULT CALLBACK SubclassProcedure(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData);
        static UINT TaskbarButtonCreatedMessage();

        const HWND m_hWnd;
        const HutaoNativeWindowSubclassCallback m_callback;
        const GCHandle m_userData;

        std::atomic<bool> m_attached{ false };
        BOOL m_isCompositionEnabled{ FALSE };
        std::atomic<bool> m_isTaskbarButtonCreated{ false };
        wil::com_ptr<ITaskbarList3> m_taskbarList;
    };
}

