#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNative : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNative,
        IHutaoNativePrivate,
        IHutaoPrivate2,
        IHutaoPrivate3,
        IHutaoNative2,
        IHutaoNative3,
        IHutaoNative4,
        IHutaoNative5,
        IHutaoNative6,
        IHutaoNative7>
    {
    public:
        HutaoNative() = default;

        // IHutaoNative
        HRESULT __stdcall MakeLoopbackSupport(IHutaoNativeLoopbackSupport** ppv) override;
        HRESULT __stdcall MakeRegistryNotification(PCWSTR keyPath, IHutaoNativeRegistryNotification** ppv) override;
        HRESULT __stdcall MakeWindowSubclass(HWND hWnd, HutaoNativeWindowSubclassCallback callback, GCHandle userData, IHutaoNativeWindowSubclass** ppv) override;
        HRESULT __stdcall MakeWindowNonRude(HWND hWnd, IHutaoNativeWindowNonRude** ppv) override;

        // IHutaoNative2
        HRESULT __stdcall MakeDeviceCapabilities(IHutaoNativeDeviceCapabilities** ppv) override;
        HRESULT __stdcall MakePhysicalDrive(IHutaoNativePhysicalDrive** ppv) override;
        HRESULT __stdcall MakeLogicalDrive(IHutaoNativeLogicalDrive** ppv) override;

        // IHutaoNative3
        HRESULT __stdcall MakeInputLowLevelKeyboardSource(IHutaoNativeInputLowLevelKeyboardSource** ppv) override;

        // IHutaoNative4
        HRESULT __stdcall MakeFileSystem(IHutaoNativeFileSystem** ppv) override;

        // IHutaoNative5
        HRESULT __stdcall MakeNotifyIcon(PCWSTR iconPath, GUID* id, IHutaoNativeNotifyIcon** ppv) override;

        // IHutaoNative6
        HRESULT __stdcall MakeHotKeyAction(HutaoNativeHotKeyActionKind kind, HutaoNativeHotKeyActionCallback callback, GCHandle userData, IHutaoNativeHotKeyAction** ppv) override;

        // IHutaoNative7
        HRESULT __stdcall MakeProcess(HutaoNativeProcessStartInfo info, IHutaoNativeProcess** ppv) override;

        // IHutaoNativePrivate
        HRESULT __stdcall IsCurrentWindowsVersionSupported(BOOL* isSupported) override;
        HRESULT __stdcall GetWindowsVersion(HutaoPrivateWindowsVersion* pVersion) override;
        HRESULT __stdcall ShowErrorMessage(PCWSTR title, PCWSTR message) override;

        // IHutaoPrivate2
        HRESULT __stdcall ExchangeGameUidForIdentifier1820(PCWSTR gameUid, byte* identifier) override;

        // IHutaoPrivate3
        HRESULT __stdcall IsAutoStartTaskActiveForThisUser(BOOL* isActive) override;
        HRESULT __stdcall CreateAutoStartTaskForThisUser(BOOL runElevated, BOOL isDEBUG) override;
        HRESULT __stdcall DeleteAutoStartTaskForThisUser() override;
        HRESULT __stdcall IsAutoStartTaskRunElevatedForThisUser(BOOL* isRunElevated) override;
        HRESULT __stdcall GetAutoStartTaskExecutablePathForThisUser(_Out_writes_z_(cchBuffer) WCHAR* buffer, DWORD cchBuffer) override;
    };
}
