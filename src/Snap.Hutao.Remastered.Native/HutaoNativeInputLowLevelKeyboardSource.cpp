#include "pch.h"
#include "HutaoNativeInputLowLevelKeyboardSource.h"

extern HMODULE g_hInstance;

namespace hutao
{
    wil::critical_section HutaoNativeInputLowLevelKeyboardSource::s_lock;
    HHOOK HutaoNativeInputLowLevelKeyboardSource::s_hook = nullptr;
    std::vector<HutaoNativeInputLowLevelKeyboardSourceCallback> HutaoNativeInputLowLevelKeyboardSource::s_callbacks;

    LRESULT CALLBACK HutaoNativeInputLowLevelKeyboardSource::LowLevelKeyboardProc(int code, WPARAM wParam, LPARAM lParam)
    {
        if (code >= 0)
        {
            auto* keyboard = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
            std::vector<HutaoNativeInputLowLevelKeyboardSourceCallback> callbacks;
            {
                auto guard = s_lock.lock();
                callbacks = s_callbacks;
            }

            for (auto callback : callbacks)
            {
                if (callback && callback(static_cast<uint>(wParam), keyboard))
                {
                    return 1;
                }
            }
        }

        return CallNextHookEx(s_hook, code, wParam, lParam);
    }

    HRESULT __stdcall HutaoNativeInputLowLevelKeyboardSource::Attach(HutaoNativeInputLowLevelKeyboardSourceCallback callback)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, callback, "The argument 'callback' must not be null.");

        auto guard = s_lock.lock();

        if (!s_hook)
        {
            RETURN_HR_IF_MSG(E_UNEXPECTED, !g_hInstance, "Module handle is null.");
            s_hook = SetWindowsHookExW(WH_KEYBOARD_LL, &LowLevelKeyboardProc, g_hInstance, 0);
            RETURN_LAST_ERROR_IF_MSG(!s_hook, "Failed to set low level keyboard hook.");
        }

        s_callbacks.push_back(callback);
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeInputLowLevelKeyboardSource::Detach(HutaoNativeInputLowLevelKeyboardSourceCallback callback)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, callback, "The argument 'callback' must not be null.");

        auto guard = s_lock.lock();

        const auto it = std::find(s_callbacks.begin(), s_callbacks.end(), callback);
        if (it != s_callbacks.end())
        {
            s_callbacks.erase(it);
        }

        if (s_callbacks.empty() && s_hook)
        {
            UnhookWindowsHookEx(s_hook);
            s_hook = nullptr;
        }

        return S_OK;
    }
}
