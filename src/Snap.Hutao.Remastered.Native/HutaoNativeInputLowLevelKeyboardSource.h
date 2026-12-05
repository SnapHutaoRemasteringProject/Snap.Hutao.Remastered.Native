#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeInputLowLevelKeyboardSource : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeInputLowLevelKeyboardSource>
    {
    public:
        HRESULT __stdcall Attach(HutaoNativeInputLowLevelKeyboardSourceCallback callback) override;
        HRESULT __stdcall Detach(HutaoNativeInputLowLevelKeyboardSourceCallback callback) override;

    private:
        static LRESULT CALLBACK LowLevelKeyboardProc(int code, WPARAM wParam, LPARAM lParam);

        static wil::critical_section s_lock;
        static HHOOK s_hook;
        static std::vector<HutaoNativeInputLowLevelKeyboardSourceCallback> s_callbacks;
    };
}
