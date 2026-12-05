#pragma once

#include "dllmain.h"
#include "pch.h"

DLL_EXPORT HRESULT __stdcall HutaoCreateInstance(hutao::IHutaoNative** ppInstance);
DLL_EXPORT HRESULT HutaoInitializeWilCallbacks(
    hutao::HutaoNativeLoggingCallback loggingCallback,
    hutao::HutaoNativeMessageCallback messageCallback);
DLL_EXPORT BOOL HutaoHResultIsWin32(HRESULT hr, hutao::WIN32_ERROR error);
DLL_EXPORT HRESULT HutaoNativeHotKeyInitializeBeforeSwitchCallback(hutao::HutaoNativeHotKeyBeforeSwitchCallback callback);
