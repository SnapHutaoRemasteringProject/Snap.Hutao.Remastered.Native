#include "pch.h"
#include "HutaoNativeRegistryNotification.h"

namespace hutao
{
    HRESULT __stdcall HutaoNativeRegistryNotification::Start(HutaoNativeRegistryNotificationCallback callback, GCHandle userData)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, callback, "The argument 'callback' must not be null.");

        wil::unique_hkey key;
        RETURN_IF_FAILED_MSG(
            wil::reg::create_unique_key_nothrow(m_rootKey, m_subKey.c_str(), key, wil::reg::key_access::read),
            "Failed to create the registry key.");

        m_watcher = wil::make_registry_watcher_nothrow(
            std::move(key),
            true,
            [callback, userData](wil::RegistryChangeKind)
            {
                callback(userData);
            });

        RETURN_HR_IF_MSG(E_OUTOFMEMORY, !m_watcher, "Failed to create the registry watcher.");
        return S_OK;
    }
}
