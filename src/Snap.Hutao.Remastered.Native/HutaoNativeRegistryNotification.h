#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeRegistryNotification : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeRegistryNotification>
    {
    public:
        HutaoNativeRegistryNotification(HKEY rootKey, std::wstring subKey)
            : m_rootKey(rootKey)
            , m_subKey(std::move(subKey))
        {
        }

        HRESULT __stdcall Start(HutaoNativeRegistryNotificationCallback callback, GCHandle userData) override;

    private:
        const HKEY m_rootKey;
        const std::wstring m_subKey;
        wil::unique_registry_watcher_nothrow m_watcher;
    };
}
