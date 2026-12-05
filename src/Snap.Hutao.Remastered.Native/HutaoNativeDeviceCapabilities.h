#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeDeviceCapabilities : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeDeviceCapabilities>
    {
    public:
        HRESULT __stdcall GetPrimaryScreenVerticalRefreshRate(int* refreshRate) override;
    };
}
