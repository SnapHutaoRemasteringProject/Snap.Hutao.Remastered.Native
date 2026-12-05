#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeWindowNonRude : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeWindowNonRude>
    {
    public:
        explicit HutaoNativeWindowNonRude(HWND hWnd)
            : m_hWnd(hWnd)
        {
        }

        HRESULT __stdcall Attach() override;
        HRESULT __stdcall Detach() override;

    private:
        const HWND m_hWnd;
        std::atomic<bool> m_attached{ false };
    };
}
