#include "pch.h"
#include "HutaoNativeLoopbackSupport.h"
#include "HutaoString.h"

#pragma comment(lib, "Ole32.lib")

namespace hutao
{
    namespace
    {
        constexpr DWORD LOOPBACK_ENUM_FLAGS = 2;
        constexpr HRESULT FIREWALL_SERVICE_NOT_RUNNING = HRESULT_FROM_WIN32(1753);
        constexpr LONG FWP_E_ALREADY_EXISTS_VALUE = 0x80320006;

        struct NetworkIsolationApi
        {
            wil::unique_hmodule module;
            decltype(&NetworkIsolationEnumAppContainers) enumerate{ nullptr };
            decltype(&NetworkIsolationFreeAppContainers) freeContainers{ nullptr };
            decltype(&NetworkIsolationGetAppContainerConfig) getConfig{ nullptr };
            decltype(&NetworkIsolationSetAppContainerConfig) setConfig{ nullptr };

            NetworkIsolationApi()
                : module(LoadLibraryW(L"FirewallAPI.dll"))
            {
                if (module)
                {
                    enumerate = reinterpret_cast<decltype(enumerate)>(GetProcAddress(module.get(), "NetworkIsolationEnumAppContainers"));
                    freeContainers = reinterpret_cast<decltype(freeContainers)>(GetProcAddress(module.get(), "NetworkIsolationFreeAppContainers"));
                    getConfig = reinterpret_cast<decltype(getConfig)>(GetProcAddress(module.get(), "NetworkIsolationGetAppContainerConfig"));
                    setConfig = reinterpret_cast<decltype(setConfig)>(GetProcAddress(module.get(), "NetworkIsolationSetAppContainerConfig"));
                }
            }

            bool IsComplete() const
            {
                return enumerate && freeContainers && getConfig && setConfig;
            }
        };

        NetworkIsolationApi& IsolationApi()
        {
            static NetworkIsolationApi api;
            return api;
        }

        struct AppContainerConfig
        {
            DWORD count{ 0 };
            PSID_AND_ATTRIBUTES entries{ nullptr };

            ~AppContainerConfig()
            {
                if (entries)
                {
                    HANDLE heap = GetProcessHeap();
                    for (DWORD i = 0; i < count; ++i)
                    {
                        if (entries[i].Sid)
                        {
                            HeapFree(heap, 0, entries[i].Sid);
                        }
                    }

                    HeapFree(heap, 0, entries);
                }
            }

            DWORD* sizeAddress()
            {
                return &count;
            }

            PSID_AND_ATTRIBUTES* put()
            {
                return &entries;
            }
        };

        struct SidGuard
        {
            PSID sid{ nullptr };
            ~SidGuard()
            {
                if (sid)
                {
                    LocalFree(sid);
                }
            }
        };
    }

    HutaoNativeLoopbackSupport::HutaoNativeLoopbackSupport()
    {
        const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        m_comInitialized = SUCCEEDED(hr);
    }

    HutaoNativeLoopbackSupport::~HutaoNativeLoopbackSupport()
    {
        if (m_comInitialized)
        {
            CoUninitialize();
        }
    }

    HRESULT __stdcall HutaoNativeLoopbackSupport::IsEnabled(PCWSTR familyName, IHutaoString** sid, BOOL* enabled)
    {
        RETURN_HR_IF_MSG(E_INVALIDARG, familyName == nullptr || *familyName == L'\0',
            "The argument 'familyName' must not be null or empty.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, sid, "The argument 'sid' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, enabled, "The argument 'enabled' must not be null.");

        *sid = nullptr;
        *enabled = false;

        RETURN_HR_IF_MSG(HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND), !IsolationApi().IsComplete(),
            "Failed to load the Network Isolation API.");

        DWORD count = 0;
        PINET_FIREWALL_APP_CONTAINER containers = nullptr;
        const DWORD enumError = IsolationApi().enumerate(LOOPBACK_ENUM_FLAGS, &count, &containers);
        if (enumError == 1780 || enumError == 1753)
        {
            *enabled = false;
            return S_OK;
        }

        if (enumError)
        {
            RETURN_WIN32_MSG(enumError, "Failed to enum App containers.");
        }

        auto freeContainers = wil::scope_exit([&]
        {
            if (containers)
            {
                IsolationApi().freeContainers(containers);
            }
        });

        if (count == 0 || containers == nullptr)
        {
            *enabled = false;
            return S_OK;
        }

        // Keep the 0.1.31 matching semantics: skip entries whose name equals
        // familyName and use the first remaining entry.
        DWORD index = 0;
        while (index < count && lstrcmpW(containers[index].appContainerName, familyName) == 0)
        {
            ++index;
        }

        if (index >= count)
        {
            *enabled = false;
            return S_OK;
        }

        wil::unique_hlocal_string sidString;
        if (!ConvertSidToStringSidW(containers[index].appContainerSid, sidString.put()))
        {
            RETURN_LAST_ERROR_MSG("Failed to convert result sid to string.");
        }

        const std::wstring sidValue = sidString.get();

        AppContainerConfig config;
        if (const DWORD configError = IsolationApi().getConfig(config.sizeAddress(), config.put()))
        {
            RETURN_WIN32_MSG(configError, "Failed to get App container config.");
        }

        for (DWORD i = 0; i < config.count; ++i)
        {
            wil::unique_hlocal_string itemSid;
            if (!ConvertSidToStringSidW(config.entries[i].Sid, itemSid.put()))
            {
                RETURN_LAST_ERROR_MSG("Failed to convert sid to string.");
            }

            if (lstrcmpW(sidValue.c_str(), itemSid.get()) != 0)
            {
                *enabled = true;
                break;
            }
        }

        *sid = HutaoString::MakeFromLocalAlloc(std::move(sidString)).detach();
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeLoopbackSupport::Enable(PCWSTR sidString)
    {
        RETURN_HR_IF_MSG(E_INVALIDARG, sidString == nullptr || *sidString == L'\0',
            "The argument 'sidString' must not be null or empty.");

        RETURN_HR_IF_MSG(HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND), !IsolationApi().IsComplete(),
            "Failed to load the Network Isolation API.");

        SidGuard sid;
        if (!ConvertStringSidToSidW(sidString, &sid.sid))
        {
            RETURN_LAST_ERROR_MSG("Failed to convert string to sid.");
        }

        AppContainerConfig config;
        if (const DWORD configError = IsolationApi().getConfig(config.sizeAddress(), config.put()))
        {
            RETURN_WIN32_MSG(configError, "Failed to get App container config.");
        }

        std::vector<SID_AND_ATTRIBUTES> entries;
        entries.reserve(static_cast<size_t>(config.count) + 1);
        for (DWORD i = 0; i < config.count; ++i)
        {
            entries.push_back(config.entries[i]);
        }

        SID_AND_ATTRIBUTES newEntry{};
        newEntry.Sid = sid.sid;
        newEntry.Attributes = 0;
        entries.push_back(newEntry);

        const DWORD error = IsolationApi().setConfig(static_cast<DWORD>(entries.size()), entries.data());
        if (error == static_cast<DWORD>(FWP_E_ALREADY_EXISTS_VALUE))
        {
            LOG_WIN32_MSG(error, "The App container is already exempt.");
            return S_OK;
        }

        if (error)
        {
            RETURN_WIN32_MSG(error, "Failed to set App container config.");
        }

        return S_OK;
    }

    HRESULT __stdcall HutaoNativeLoopbackSupport::IsPublicFirewallEnabled(BOOL* enabled)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, enabled, "The argument 'enabled' must not be null.");
        *enabled = false;

        wil::com_ptr<INetFwPolicy2> policy;
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(__uuidof(NetFwPolicy2), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(policy.put())),
            "Failed to create NetFwPolicy2.");

        VARIANT_BOOL firewallEnabled = VARIANT_FALSE;
        const HRESULT hr = policy->get_FirewallEnabled(NET_FW_PROFILE2_PUBLIC, &firewallEnabled);
        if (hr == FIREWALL_SERVICE_NOT_RUNNING)
        {
            *enabled = false;
            return S_OK;
        }
        RETURN_IF_FAILED_MSG(hr, "Failed to check whether the firewall is enabled.");

        *enabled = firewallEnabled == VARIANT_TRUE;
        return S_OK;
    }
}



