#include "pch.h"
#include "HutaoNative.h"

#include "HutaoNativeDeviceCapabilities.h"
#include "HutaoNativeFileSystem.h"
#include "HutaoNativeHotKeyAction.h"
#include "HutaoNativeInputLowLevelKeyboardSource.h"
#include "HutaoNativeLogicalDrive.h"
#include "HutaoNativeLoopbackSupport.h"
#include "HutaoNativeNotifyIcon.h"
#include "HutaoNativePhysicalDrive.h"
#include "HutaoNativeProcess.h"
#include "HutaoNativeRegistryNotification.h"
#include "HutaoNativeWindowNonRude.h"
#include "HutaoNativeWindowSubclass.h"

#include <comdef.h>
#include <strsafe.h>

#pragma comment(lib, "Taskschd.lib")
#pragma comment(lib, "Ole32.lib")

namespace hutao
{
    namespace
    {
        constexpr DWORD USERNAME_DOMAIN_LEN = DNLEN + UNLEN + 2;
        constexpr DWORD USERNAME_LEN = UNLEN + 1;

        std::wstring GetWindowsAppsAliasPath(PCWSTR exeName)
        {
            std::wstring localAppData(MAX_PATH, L'\0');
            DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData.data(), static_cast<DWORD>(localAppData.size()));
            if (length == 0 || length >= localAppData.size())
            {
                return {};
            }

            localAppData.resize(length);
            localAppData += L"\\Microsoft\\WindowsApps\\";
            localAppData += exeName;
            return localAppData;
        }

        HRESULT GetCurrentUserAndTaskName(
            _Out_writes_z_(USERNAME_DOMAIN_LEN) WCHAR* usernameDomain,
            _Out_writes_z_(USERNAME_LEN) WCHAR* username,
            std::wstring& taskName)
        {
            RETURN_HR_IF_NULL_MSG(E_POINTER, usernameDomain, "The argument 'usernameDomain' must not be null.");
            RETURN_HR_IF_NULL_MSG(E_POINTER, username, "The argument 'username' must not be null.");

            if (!GetEnvironmentVariableW(L"USERNAME", username, USERNAME_LEN))
            {
                RETURN_LAST_ERROR_MSG("Failed to get USERNAME.");
            }

            if (!GetEnvironmentVariableW(L"USERDOMAIN", usernameDomain, USERNAME_DOMAIN_LEN))
            {
                RETURN_LAST_ERROR_MSG("Failed to get USERDOMAIN.");
            }

            RETURN_IF_FAILED(StringCchCatW(usernameDomain, USERNAME_DOMAIN_LEN, L"\\"));
            RETURN_IF_FAILED(StringCchCatW(usernameDomain, USERNAME_DOMAIN_LEN, username));

            taskName = L"Autorun for ";
            taskName += username;
            return S_OK;
        }

        HRESULT ConnectTaskService(wil::com_ptr<ITaskService>& service)
        {
            RETURN_IF_FAILED(CoCreateInstance(
                CLSID_TaskScheduler,
                nullptr,
                CLSCTX_INPROC_SERVER,
                IID_PPV_ARGS(service.put())));

            RETURN_IF_FAILED(service->Connect(_variant_t(), _variant_t(), _variant_t(), _variant_t()));
            return S_OK;
        }

        HRESULT GetOrCreateHutaoFolder(ITaskService* service, wil::com_ptr<ITaskFolder>& folder)
        {
            RETURN_HR_IF_NULL_MSG(E_POINTER, service, "The argument 'service' must not be null.");

            HRESULT hr = service->GetFolder(_bstr_t(L"\\Hutao"), folder.put());
            if (SUCCEEDED(hr))
            {
                return S_OK;
            }

            wil::com_ptr<ITaskFolder> root;
            RETURN_IF_FAILED(service->GetFolder(_bstr_t(L"\\"), root.put()));
            RETURN_IF_FAILED(root->CreateFolder(_bstr_t(L"\\Hutao"), _variant_t(L""), folder.put()));
            return S_OK;
        }

        HRESULT GetHutaoFolder(ITaskService* service, wil::com_ptr<ITaskFolder>& folder)
        {
            RETURN_HR_IF_NULL_MSG(E_POINTER, service, "The argument 'service' must not be null.");
            RETURN_IF_FAILED(service->GetFolder(_bstr_t(L"\\Hutao"), folder.put()));
            return S_OK;
        }

        HRESULT CreateAutoStartTask(bool runElevated, bool isDebug)
        {
            WCHAR usernameDomain[USERNAME_DOMAIN_LEN]{};
            WCHAR username[USERNAME_LEN]{};
            std::wstring taskName;
            RETURN_IF_FAILED(GetCurrentUserAndTaskName(usernameDomain, username, taskName));

            std::wstring actionPath;
            std::wstring actionArguments;

            if (!runElevated)
            {
                UINT32 packageFamilyNameLength = 0;
                LONG packageResult = GetCurrentPackageFamilyName(&packageFamilyNameLength, nullptr);
                if (packageResult == ERROR_INSUFFICIENT_BUFFER && packageFamilyNameLength > 0)
                {
                    std::wstring packageFamilyName(packageFamilyNameLength, L'\0');
                    packageResult = GetCurrentPackageFamilyName(&packageFamilyNameLength, packageFamilyName.data());
                    if (packageResult == ERROR_SUCCESS)
                    {
                        if (!packageFamilyName.empty() && packageFamilyName.back() == L'\0')
                        {
                            packageFamilyName.pop_back();
                        }

                        actionPath = L"explorer.exe";
                        actionArguments = L"shell:appsFolder\\";
                        actionArguments += packageFamilyName;
                        actionArguments += L"!App";
                    }
                }
            }

            if (actionPath.empty())
            {
                actionPath = GetWindowsAppsAliasPath(isDebug ? L"shdev.exe" : L"sh.exe");
            }

            wil::com_ptr<ITaskService> service;
            RETURN_IF_FAILED(ConnectTaskService(service));

            wil::com_ptr<ITaskFolder> taskFolder;
            RETURN_IF_FAILED(GetOrCreateHutaoFolder(service.get(), taskFolder));

            // If the task already exists, just make sure it is enabled.
            {
                wil::com_ptr<IRegisteredTask> existingTask;
                if (SUCCEEDED(taskFolder->GetTask(_bstr_t(taskName.c_str()), existingTask.put())) && existingTask)
                {
                    return existingTask->put_Enabled(VARIANT_TRUE);
                }
            }

            wil::com_ptr<ITaskDefinition> task;
            RETURN_IF_FAILED(service->NewTask(0, task.put()));

            wil::com_ptr<IRegistrationInfo> regInfo;
            RETURN_IF_FAILED(task->get_RegistrationInfo(regInfo.put()));
            RETURN_IF_FAILED(regInfo->put_Author(_bstr_t(usernameDomain)));

            wil::com_ptr<ITaskSettings> settings;
            RETURN_IF_FAILED(task->get_Settings(settings.put()));
            RETURN_IF_FAILED(settings->put_StartWhenAvailable(VARIANT_FALSE));
            RETURN_IF_FAILED(settings->put_StopIfGoingOnBatteries(VARIANT_FALSE));
            RETURN_IF_FAILED(settings->put_ExecutionTimeLimit(_bstr_t(L"PT0S")));
            RETURN_IF_FAILED(settings->put_DisallowStartIfOnBatteries(VARIANT_FALSE));
            RETURN_IF_FAILED(settings->put_Priority(4));

            {
                wil::com_ptr<ITriggerCollection> triggerCollection;
                RETURN_IF_FAILED(task->get_Triggers(triggerCollection.put()));

                wil::com_ptr<ITrigger> trigger;
                RETURN_IF_FAILED(triggerCollection->Create(TASK_TRIGGER_LOGON, trigger.put()));

                wil::com_ptr<ILogonTrigger> logonTrigger;
                RETURN_IF_FAILED(trigger->QueryInterface(IID_PPV_ARGS(logonTrigger.put())));
                RETURN_IF_FAILED(logonTrigger->put_Id(_bstr_t(L"Trigger1")));
                RETURN_IF_FAILED(logonTrigger->put_UserId(_bstr_t(usernameDomain)));
            }

            {
                wil::com_ptr<IActionCollection> actionCollection;
                RETURN_IF_FAILED(task->get_Actions(actionCollection.put()));

                wil::com_ptr<IAction> action;
                RETURN_IF_FAILED(actionCollection->Create(TASK_ACTION_EXEC, action.put()));

                wil::com_ptr<IExecAction> execAction;
                RETURN_IF_FAILED(action->QueryInterface(IID_PPV_ARGS(execAction.put())));
                RETURN_IF_FAILED(execAction->put_Path(_bstr_t(actionPath.c_str())));
                if (!actionArguments.empty())
                {
                    RETURN_IF_FAILED(execAction->put_Arguments(_bstr_t(actionArguments.c_str())));
                }
            }

            {
                wil::com_ptr<IPrincipal> principal;
                RETURN_IF_FAILED(task->get_Principal(principal.put()));
                RETURN_IF_FAILED(principal->put_Id(_bstr_t(L"Principal1")));
                RETURN_IF_FAILED(principal->put_UserId(_bstr_t(usernameDomain)));
                RETURN_IF_FAILED(principal->put_LogonType(TASK_LOGON_INTERACTIVE_TOKEN));
                RETURN_IF_FAILED(principal->put_RunLevel(runElevated ? TASK_RUNLEVEL_HIGHEST : TASK_RUNLEVEL_LUA));
            }

            _variant_t fullAccessForEveryone = L"D:(A;;FA;;;WD)";
            wil::com_ptr<IRegisteredTask> registeredTask;
            RETURN_IF_FAILED(taskFolder->RegisterTaskDefinition(
                _bstr_t(taskName.c_str()),
                task.get(),
                TASK_CREATE_OR_UPDATE,
                _variant_t(usernameDomain),
                _variant_t(),
                TASK_LOGON_INTERACTIVE_TOKEN,
                fullAccessForEveryone,
                registeredTask.put()));

            return S_OK;
        }

        HRESULT DeleteAutoStartTask()
        {
            WCHAR usernameDomain[USERNAME_DOMAIN_LEN]{};
            WCHAR username[USERNAME_LEN]{};
            std::wstring taskName;
            RETURN_IF_FAILED(GetCurrentUserAndTaskName(usernameDomain, username, taskName));

            wil::com_ptr<ITaskService> service;
            RETURN_IF_FAILED(ConnectTaskService(service));

            wil::com_ptr<ITaskFolder> taskFolder;
            HRESULT hr = GetHutaoFolder(service.get(), taskFolder);
            if (FAILED(hr))
            {
                if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ||
                    hr == HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))
                {
                    return S_OK;
                }

                return hr;
            }

            hr = taskFolder->DeleteTask(_bstr_t(taskName.c_str()), 0);
            if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ||
                hr == HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))
            {
                return S_OK;
            }

            return hr;
        }

        HRESULT IsAutoStartTaskActive(BOOL* isActive)
        {
            RETURN_HR_IF_NULL_MSG(E_POINTER, isActive, "The argument 'isActive' must not be null.");
            *isActive = FALSE;

            WCHAR usernameDomain[USERNAME_DOMAIN_LEN]{};
            WCHAR username[USERNAME_LEN]{};
            std::wstring taskName;
            RETURN_IF_FAILED(GetCurrentUserAndTaskName(usernameDomain, username, taskName));

            wil::com_ptr<ITaskService> service;
            RETURN_IF_FAILED(ConnectTaskService(service));

            wil::com_ptr<ITaskFolder> taskFolder;
            HRESULT hr = GetHutaoFolder(service.get(), taskFolder);
            if (FAILED(hr))
            {
                if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ||
                    hr == HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))
                {
                    return S_OK;
                }

                return hr;
            }

            wil::com_ptr<IRegisteredTask> task;
            hr = taskFolder->GetTask(_bstr_t(taskName.c_str()), task.put());
            if (FAILED(hr))
            {
                if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ||
                    hr == HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))
                {
                    return S_OK;
                }

                return hr;
            }

            VARIANT_BOOL enabled = VARIANT_FALSE;
            RETURN_IF_FAILED(task->get_Enabled(&enabled));
            *isActive = enabled == VARIANT_TRUE ? TRUE : FALSE;
            return S_OK;
        }

        HRESULT IsAutoStartTaskRunElevated(BOOL* isRunElevated)
        {
            RETURN_HR_IF_NULL_MSG(E_POINTER, isRunElevated, "The argument 'isRunElevated' must not be null.");
            *isRunElevated = FALSE;

            WCHAR usernameDomain[USERNAME_DOMAIN_LEN]{};
            WCHAR username[USERNAME_LEN]{};
            std::wstring taskName;
            RETURN_IF_FAILED(GetCurrentUserAndTaskName(usernameDomain, username, taskName));

            wil::com_ptr<ITaskService> service;
            RETURN_IF_FAILED(ConnectTaskService(service));

            wil::com_ptr<ITaskFolder> taskFolder;
            HRESULT hr = GetHutaoFolder(service.get(), taskFolder);
            if (FAILED(hr))
            {
                if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ||
                    hr == HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))
                {
                    return S_OK;
                }

                return hr;
            }

            wil::com_ptr<IRegisteredTask> task;
            hr = taskFolder->GetTask(_bstr_t(taskName.c_str()), task.put());
            if (FAILED(hr))
            {
                if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ||
                    hr == HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))
                {
                    return S_OK;
                }

                return hr;
            }

            wil::com_ptr<ITaskDefinition> definition;
            RETURN_IF_FAILED(task->get_Definition(definition.put()));

            wil::com_ptr<IPrincipal> principal;
            RETURN_IF_FAILED(definition->get_Principal(principal.put()));

            TASK_RUNLEVEL_TYPE runLevel = TASK_RUNLEVEL_LUA;
            RETURN_IF_FAILED(principal->get_RunLevel(&runLevel));
            *isRunElevated = runLevel == TASK_RUNLEVEL_HIGHEST ? TRUE : FALSE;
            return S_OK;
        }

        HRESULT GetAutoStartTaskExecutablePath(WCHAR* buffer, DWORD cchBuffer)
        {
            RETURN_HR_IF_NULL_MSG(E_POINTER, buffer, "The argument 'buffer' must not be null.");
            RETURN_HR_IF(E_INVALIDARG, cchBuffer == 0);
            buffer[0] = L'\0';

            WCHAR usernameDomain[USERNAME_DOMAIN_LEN]{};
            WCHAR username[USERNAME_LEN]{};
            std::wstring taskName;
            RETURN_IF_FAILED(GetCurrentUserAndTaskName(usernameDomain, username, taskName));

            wil::com_ptr<ITaskService> service;
            RETURN_IF_FAILED(ConnectTaskService(service));

            wil::com_ptr<ITaskFolder> taskFolder;
            RETURN_IF_FAILED(GetHutaoFolder(service.get(), taskFolder));

            wil::com_ptr<IRegisteredTask> task;
            RETURN_IF_FAILED(taskFolder->GetTask(_bstr_t(taskName.c_str()), task.put()));

            wil::com_ptr<ITaskDefinition> definition;
            RETURN_IF_FAILED(task->get_Definition(definition.put()));

            wil::com_ptr<IActionCollection> actions;
            RETURN_IF_FAILED(definition->get_Actions(actions.put()));

            wil::com_ptr<IAction> action;
            RETURN_IF_FAILED(actions->get_Item(1, action.put()));

            wil::com_ptr<IExecAction> execAction;
            RETURN_IF_FAILED(action->QueryInterface(IID_PPV_ARGS(execAction.put())));

            BSTR path = nullptr;
            RETURN_IF_FAILED(execAction->get_Path(&path));
            RETURN_HR_IF(E_NOT_FOUND_HRESULT, path == nullptr);

            HRESULT hr = StringCchCopyW(buffer, cchBuffer, path);
            SysFreeString(path);
            return hr;
        }

        struct CoApartment
        {
            HRESULT hr;

            CoApartment()
                : hr(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))
            {
            }

            ~CoApartment()
            {
                if (SUCCEEDED(hr))
                {
                    CoUninitialize();
                }
            }

            HRESULT Result() const
            {
                return hr == RPC_E_CHANGED_MODE ? S_OK : hr;
            }
        };

        bool IsVersionGreaterOrEqual(
            const HutaoPrivateWindowsVersion& version,
            DWORD major,
            DWORD minor,
            DWORD build,
            DWORD revision)
        {
            if (version.major != major)
            {
                return version.major > major;
            }

            if (version.minor != minor)
            {
                return version.minor > minor;
            }

            if (version.build != build)
            {
                return version.build > build;
            }

            return version.revision >= revision;
        }
    }

    HRESULT __stdcall HutaoNative::MakeLoopbackSupport(IHutaoNativeLoopbackSupport** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;
        RETURN_IF_FAILED_MSG(Microsoft::WRL::Make<HutaoNativeLoopbackSupport>().CopyTo(ppv), "Failed to make HutaoNativeLoopbackSupport");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeRegistryNotification(PCWSTR keyPath, IHutaoNativeRegistryNotification** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, keyPath, "The argument 'keyPath' must not be null.");
        *ppv = nullptr;

        std::wstring_view path{ keyPath };
        const size_t separator = path.find(L'\\');
        RETURN_HR_IF_MSG(E_INVALIDARG, separator == std::wstring_view::npos,
            "The keyPath must start with a predefined key name and a '\\'.");

        const std::wstring_view rootName = path.substr(0, separator);
        const std::wstring subKey(path.substr(separator + 1));

        HKEY rootKey = nullptr;
        if (rootName == L"HKEY_CLASSES_ROOT")
        {
            rootKey = HKEY_CLASSES_ROOT;
        }
        else if (rootName == L"HKEY_CURRENT_USER")
        {
            rootKey = HKEY_CURRENT_USER;
        }
        else if (rootName == L"HKEY_LOCAL_MACHINE")
        {
            rootKey = HKEY_LOCAL_MACHINE;
        }
        else if (rootName == L"HKEY_USERS")
        {
            rootKey = HKEY_USERS;
        }
        else if (rootName == L"HKEY_CURRENT_CONFIG")
        {
            rootKey = HKEY_CURRENT_CONFIG;
        }
        else
        {
            RETURN_HR_MSG(E_INVALIDARG, "No predefined key matches the provided key name.");
        }

        RETURN_IF_FAILED_MSG(
            Microsoft::WRL::Make<HutaoNativeRegistryNotification>(rootKey, subKey).CopyTo(ppv),
            "Failed to make HutaoNativeRegistryNotification");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeWindowSubclass(
        HWND hWnd,
        HutaoNativeWindowSubclassCallback callback,
        GCHandle userData,
        IHutaoNativeWindowSubclass** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, callback, "The argument 'callback' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;

        RETURN_IF_FAILED_MSG(
            Microsoft::WRL::Make<HutaoNativeWindowSubclass>(hWnd, callback, userData).CopyTo(ppv),
            "Failed to make HutaoNativeWindowSubclass");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeWindowNonRude(HWND hWnd, IHutaoNativeWindowNonRude** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;
        RETURN_IF_FAILED_MSG(Microsoft::WRL::Make<HutaoNativeWindowNonRude>(hWnd).CopyTo(ppv), "Failed to make HutaoNativeWindowNonRude");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeDeviceCapabilities(IHutaoNativeDeviceCapabilities** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;
        RETURN_IF_FAILED_MSG(Microsoft::WRL::Make<HutaoNativeDeviceCapabilities>().CopyTo(ppv), "Failed to make HutaoNativeDeviceCapabilities");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakePhysicalDrive(IHutaoNativePhysicalDrive** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;
        RETURN_IF_FAILED_MSG(Microsoft::WRL::Make<HutaoNativePhysicalDrive>().CopyTo(ppv), "Failed to make HutaoNativePhysicalDrive");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeLogicalDrive(IHutaoNativeLogicalDrive** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;
        RETURN_IF_FAILED_MSG(Microsoft::WRL::Make<HutaoNativeLogicalDrive>().CopyTo(ppv), "Failed to make HutaoNativeLogicalDrive");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeInputLowLevelKeyboardSource(IHutaoNativeInputLowLevelKeyboardSource** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;
        RETURN_IF_FAILED_MSG(
            Microsoft::WRL::Make<HutaoNativeInputLowLevelKeyboardSource>().CopyTo(ppv),
            "Failed to make HutaoNativeInputLowLevelKeyboardSource");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeFileSystem(IHutaoNativeFileSystem** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;
        RETURN_IF_FAILED_MSG(Microsoft::WRL::Make<HutaoNativeFileSystem>().CopyTo(ppv), "Failed to make HutaoNativeFileSystem");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeNotifyIcon(PCWSTR iconPath, GUID* id, IHutaoNativeNotifyIcon** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, id, "The argument 'id' must not be null.");
        *ppv = nullptr;

        HRESULT result = S_OK;
        auto notifyIcon = Microsoft::WRL::Make<HutaoNativeNotifyIcon>(iconPath, *id, &result);
        RETURN_IF_FAILED_MSG(result, "The constructor of HutaoNativeNotifyIcon failed");
        RETURN_IF_FAILED_MSG(notifyIcon.CopyTo(ppv), "Failed to make HutaoNativeNotifyIcon");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeHotKeyAction(
        HutaoNativeHotKeyActionKind kind,
        HutaoNativeHotKeyActionCallback callback,
        GCHandle userData,
        IHutaoNativeHotKeyAction** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;

        HRESULT result = S_OK;
        auto hotKeyAction = Microsoft::WRL::Make<HutaoNativeHotKeyAction>(kind, callback, userData, &result);
        RETURN_IF_FAILED_MSG(result, "The constructor of HutaoNativeHotKeyAction failed");
        RETURN_IF_FAILED_MSG(hotKeyAction.CopyTo(ppv), "Failed to make HutaoNativeHotKeyAction");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::MakeProcess(HutaoNativeProcessStartInfo info, IHutaoNativeProcess** ppv)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, ppv, "The argument 'ppv' must not be null.");
        *ppv = nullptr;
        RETURN_IF_FAILED_MSG(Microsoft::WRL::Make<HutaoNativeProcess>(info).CopyTo(ppv), "Failed to make HutaoNativeProcess");
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::IsCurrentWindowsVersionSupported(BOOL* isSupported)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, isSupported, "The argument 'isSupported' must not be null.");

        HutaoPrivateWindowsVersion version{};
        RETURN_IF_FAILED(GetWindowsVersion(&version));

        *isSupported = IsVersionGreaterOrEqual(version, 10, 0, 19045, 5371) ? TRUE : FALSE;
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::GetWindowsVersion(HutaoPrivateWindowsVersion* pVersion)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, pVersion, "The argument 'pVersion' must not be null.");

        wil::unique_hkey key;
        RETURN_IF_FAILED_MSG(
            wil::reg::open_unique_key_nothrow(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", key),
            "Failed to open registry key");

        RETURN_IF_FAILED_MSG(
            wil::reg::get_value_dword_nothrow(key.get(), L"CurrentMajorVersionNumber", &pVersion->major),
            "Failed to get registry value");
        RETURN_IF_FAILED_MSG(
            wil::reg::get_value_dword_nothrow(key.get(), L"CurrentMinorVersionNumber", &pVersion->minor),
            "Failed to get registry value");

        wil::unique_cotaskmem_string buildNumber;
        RETURN_IF_FAILED_MSG(
            wil::reg::get_value_string_nothrow(key.get(), L"CurrentBuildNumber", buildNumber),
            "Failed to get registry value");

        try
        {
            pVersion->build = static_cast<UINT>(std::stoul(buildNumber.get()));
        }
        catch (const std::exception&)
        {
            RETURN_HR_MSG(E_FAIL, "Failed to convert the build number.");
        }

        RETURN_IF_FAILED_MSG(
            wil::reg::get_value_dword_nothrow(key.get(), L"UBR", &pVersion->revision),
            "Failed to get registry value");

        return S_OK;
    }

    HRESULT __stdcall HutaoNative::ShowErrorMessage(PCWSTR title, PCWSTR message)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, title, "The argument 'title' must not be null.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, message, "The argument 'message' must not be null.");

        if (MessageBoxExW(nullptr, message, title, MB_OK | MB_ICONERROR | MB_TASKMODAL | MB_SETFOREGROUND | MB_TOPMOST, 0) == 0)
        {
            RETURN_LAST_ERROR_MSG("Failed to show the message box.");
        }

        return S_OK;
    }

    HRESULT __stdcall HutaoNative::ExchangeGameUidForIdentifier1820(PCWSTR gameUid, byte* identifier)
    {
        RETURN_HR_IF_MSG(E_INVALIDARG, gameUid == nullptr || *gameUid == L'\0',
            "The argument 'gameUid' must not be null or empty.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, identifier, "The argument 'identifier' must not be null.");

        const size_t length = wcslen(gameUid);
        RETURN_HR_IF_MSG(E_INVALIDARG, length < 9, "Game Uid must be at least 9 characters long.");

        std::wstring value(gameUid);
        for (wchar_t& ch : value)
        {
            const int random = rand();
            const WORD key = static_cast<WORD>(((static_cast<BYTE>(random + random / 255) << 8) | 0x9B));
            ch = static_cast<wchar_t>(_rotr16(static_cast<WORD>(ch) ^ key, 12));
        }

        memcpy(identifier, value.data(), length * sizeof(wchar_t));
        return S_OK;
    }

    HRESULT __stdcall HutaoNative::IsAutoStartTaskActiveForThisUser(BOOL* isActive)
    {
        CoApartment coInit;
        RETURN_IF_FAILED(coInit.Result());
        return IsAutoStartTaskActive(isActive);
    }

    HRESULT __stdcall HutaoNative::CreateAutoStartTaskForThisUser(BOOL runElevated, BOOL isDEBUG)
    {
        CoApartment coInit;
        RETURN_IF_FAILED(coInit.Result());
        return CreateAutoStartTask(runElevated == TRUE, isDEBUG == TRUE);
    }

    HRESULT __stdcall HutaoNative::DeleteAutoStartTaskForThisUser()
    {
        CoApartment coInit;
        RETURN_IF_FAILED(coInit.Result());
        return DeleteAutoStartTask();
    }

    HRESULT __stdcall HutaoNative::IsAutoStartTaskRunElevatedForThisUser(BOOL* isRunElevated)
    {
        CoApartment coInit;
        RETURN_IF_FAILED(coInit.Result());
        return IsAutoStartTaskRunElevated(isRunElevated);
    }

    HRESULT __stdcall HutaoNative::GetAutoStartTaskExecutablePathForThisUser(WCHAR* buffer, DWORD cchBuffer)
    {
        CoApartment coInit;
        RETURN_IF_FAILED(coInit.Result());
        return GetAutoStartTaskExecutablePath(buffer, cchBuffer);
    }
}

