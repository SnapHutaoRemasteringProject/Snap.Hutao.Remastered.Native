#include "pch.h"
#include "HotKeyCallbackManager.h"

namespace hutao
{
    namespace
    {
        wil::critical_section g_lock;
        HutaoNativeHotKeyBeforeSwitchCallback g_callback{ nullptr };
    }

    void SetHotKeyBeforeSwitchCallback(HutaoNativeHotKeyBeforeSwitchCallback callback)
    {
        auto guard = g_lock.lock();
        g_callback = callback;
    }

    bool InvokeHotKeyBeforeSwitchCallback()
    {
        HutaoNativeHotKeyBeforeSwitchCallback callback = nullptr;
        {
            auto guard = g_lock.lock();
            callback = g_callback;
        }

        if (!callback)
        {
            return true;
        }

        return callback() != FALSE;
    }
}
