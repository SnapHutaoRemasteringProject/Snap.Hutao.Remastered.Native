#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeLoopbackSupport : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeLoopbackSupport,
        IHutaoNativeLoopbackSupport2>
    {
    public:
        HutaoNativeLoopbackSupport();
        ~HutaoNativeLoopbackSupport() override;

        HRESULT __stdcall IsEnabled(PCWSTR familyName, IHutaoString** sid, BOOL* enabled) override;
        HRESULT __stdcall Enable(PCWSTR sidString) override;
        HRESULT __stdcall IsPublicFirewallEnabled(BOOL* enabled) override;

    private:
        bool m_comInitialized{ false };
    };
}

