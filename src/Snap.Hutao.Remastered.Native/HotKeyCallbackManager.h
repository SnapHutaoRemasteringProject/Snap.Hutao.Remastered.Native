#pragma once

#include "pch.h"

namespace hutao
{
    void SetHotKeyBeforeSwitchCallback(HutaoNativeHotKeyBeforeSwitchCallback callback);
    bool InvokeHotKeyBeforeSwitchCallback();
}
