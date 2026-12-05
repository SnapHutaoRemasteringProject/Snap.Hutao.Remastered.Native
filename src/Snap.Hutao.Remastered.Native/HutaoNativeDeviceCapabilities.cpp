#include "pch.h"
#include "HutaoNativeDeviceCapabilities.h"

namespace hutao
{
    HRESULT __stdcall HutaoNativeDeviceCapabilities::GetPrimaryScreenVerticalRefreshRate(int* refreshRate)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, refreshRate, "The argument 'refreshRate' must not be null.");

        auto hdc = wil::GetDC(nullptr);
        RETURN_HR_IF_NULL_MSG(E_FAIL, hdc, "Failed to get DC.");

        *refreshRate = GetDeviceCaps(hdc.get(), VREFRESH);
        return S_OK;
    }
}
