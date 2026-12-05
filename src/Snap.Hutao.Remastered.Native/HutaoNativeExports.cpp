#include "pch.h"
#include "dllmain.h"
#include "HutaoNativeExports.h"

#include "HutaoNative.h"
#include "HotKeyCallbackManager.h"
#include "WilCallbacksManager.h"

DLL_EXPORT HRESULT __stdcall HutaoCreateInstance(hutao::IHutaoNative** ppInstance)
{
    RETURN_HR_IF_NULL_MSG(E_POINTER, ppInstance, "The argument 'ppInstance' must not be null.");
    *ppInstance = nullptr;
    RETURN_IF_FAILED_MSG(Microsoft::WRL::Make<hutao::HutaoNative>().CopyTo(ppInstance), "Failed to make HutaoNative.");
    return S_OK;
}

DLL_EXPORT HRESULT HutaoInitializeWilCallbacks(
    hutao::HutaoNativeLoggingCallback loggingCallback,
    hutao::HutaoNativeMessageCallback messageCallback)
{
    hutao::InitializeWilCallbacks(loggingCallback, messageCallback);
    return S_OK;
}

DLL_EXPORT BOOL HutaoHResultIsWin32(HRESULT hr, hutao::WIN32_ERROR error)
{
    if (static_cast<LONG>(error) > 0)
    {
        error = static_cast<hutao::WIN32_ERROR>((static_cast<WORD>(error)) | 0x80070000);
    }

    return static_cast<HRESULT>(error) == hr ? TRUE : FALSE;
}

DLL_EXPORT HRESULT HutaoNativeHotKeyInitializeBeforeSwitchCallback(hutao::HutaoNativeHotKeyBeforeSwitchCallback callback)
{
    hutao::SetHotKeyBeforeSwitchCallback(callback);
    return S_OK;
}

