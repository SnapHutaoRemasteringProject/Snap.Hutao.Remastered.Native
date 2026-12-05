#include "pch.h"
#include "WilCallbacksManager.h"

namespace hutao
{
    void InitializeWilCallbacks(HutaoNativeLoggingCallback loggingCallback, HutaoNativeMessageCallback messageCallback)
    {
        wil::details::g_pfnLoggingCallback =
            reinterpret_cast<decltype(wil::details::g_pfnLoggingCallback)>(loggingCallback);
        wil::g_pfnResultLoggingCallback =
            reinterpret_cast<decltype(wil::g_pfnResultLoggingCallback)>(messageCallback);
        wil::details::g_resultMessageCallbackSet = messageCallback != nullptr;
    }
}

