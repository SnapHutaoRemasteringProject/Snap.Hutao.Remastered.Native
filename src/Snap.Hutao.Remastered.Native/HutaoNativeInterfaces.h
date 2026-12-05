#pragma once

#include <Windows.h>
#include <unknwn.h>
#include <rpcndr.h>
#include "types.h"
#include "FailureInfo.h"

namespace hutao
{

    using HutaoNativeWindowSubclassCallback = BOOL(__stdcall*)(HWND, UINT, WPARAM, LPARAM, GCHandle, LRESULT*);
    using HutaoNativeRegistryNotificationCallback = void(__stdcall*)(GCHandle);
    using HutaoNativeHotKeyActionCallback = void(__stdcall*)(BOOL, GCHandle);
    using HutaoNativeHotKeyBeforeSwitchCallback = BOOL(__stdcall*)();
    using HutaoNativeNotifyIconCallback = void(__stdcall*)(HutaoNativeNotifyIconCallbackKind, RECT, POINT, GCHandle);
    using HutaoNativeInputLowLevelKeyboardSourceCallback = BOOL(__stdcall*)(uint, KBDLLHOOKSTRUCT*);
    using HutaoNativeLoggingCallback = void(__stdcall*)(FailureInfo*);
    using HutaoNativeMessageCallback = void(__stdcall*)(FailureInfo*, PWSTR, ULONG64);

    MIDL_INTERFACE("F1F44E9E-858D-4746-B44E-213A1DDA4510")
    IHutaoString : public IUnknown
    {
        virtual HRESULT __stdcall GetBuffer(LPCWSTR* buffer) = 0;
    };

    MIDL_INTERFACE("8607ACE4-313C-4C26-B1FB-CA11173B6953")
    IHutaoNativeLoopbackSupport : public IUnknown
    {
        virtual HRESULT __stdcall IsEnabled(PCWSTR familyName, IHutaoString** sid, BOOL* enabled) = 0;
        virtual HRESULT __stdcall Enable(PCWSTR sidString) = 0;
    };

    MIDL_INTERFACE("A5D67980-F495-4F52-BEF0-27D047E20174")
    IHutaoNativeLoopbackSupport2 : public IUnknown
    {
        virtual HRESULT __stdcall IsPublicFirewallEnabled(BOOL* enabled) = 0;
    };

    MIDL_INTERFACE("EF118E91-8AD9-4C27-997D-DAF8910B34BE")
    IHutaoNativeRegistryNotification : public IUnknown
    {
        virtual HRESULT __stdcall Start(HutaoNativeRegistryNotificationCallback callback, GCHandle userData) = 0;
    };

    MIDL_INTERFACE("9631921E-A6CA-4150-9939-99B5467B2FD6")
    IHutaoNativeWindowSubclass : public IUnknown
    {
        virtual HRESULT __stdcall Attach() = 0;
        virtual HRESULT __stdcall Detach() = 0;
    };

    MIDL_INTERFACE("D3D8B1C9-C83D-472B-AE9C-B65618B0F3AE")
    IHutaoNativeWindowSubclass2 : public IUnknown
    {
        virtual HRESULT __stdcall InitializeTaskbarProgress() = 0;
        virtual HRESULT __stdcall SetTaskbarProgress(UINT32 flags, ULONGLONG value, ULONGLONG maximum) = 0;
    };

    MIDL_INTERFACE("A0AD4485-702B-44B6-B48E-F82240EBBAEF")
    IHutaoNativeWindowNonRude : public IUnknown
    {
        virtual HRESULT __stdcall Attach() = 0;
        virtual HRESULT __stdcall Detach() = 0;
    };

    MIDL_INTERFACE("1A6980D9-EB36-4E3E-86E7-3665C57C6E8D")
    IHutaoNativePrivate : public IUnknown
    {
        virtual HRESULT __stdcall IsCurrentWindowsVersionSupported(BOOL* isSupported) = 0;
        virtual HRESULT __stdcall GetWindowsVersion(HutaoPrivateWindowsVersion* pVersion) = 0;
        virtual HRESULT __stdcall ShowErrorMessage(PCWSTR title, PCWSTR message) = 0;
    };

    MIDL_INTERFACE("4E5D37CF-5F38-4FF2-9059-DF39CA696365")
    IHutaoPrivate2 : public IUnknown
    {
        virtual HRESULT __stdcall ExchangeGameUidForIdentifier1820(PCWSTR gameUid, byte* identifier) = 0;
    };

    MIDL_INTERFACE("6A38A46E-DAE6-4C37-BE63-30F37E40A35E")
    IHutaoPrivate3 : public IUnknown
    {
        virtual HRESULT __stdcall IsAutoStartTaskActiveForThisUser(BOOL* isActive) = 0;
        virtual HRESULT __stdcall CreateAutoStartTaskForThisUser(BOOL runElevated, BOOL isDEBUG) = 0;
        virtual HRESULT __stdcall DeleteAutoStartTaskForThisUser() = 0;
        virtual HRESULT __stdcall IsAutoStartTaskRunElevatedForThisUser(BOOL* isRunElevated) = 0;
        virtual HRESULT __stdcall GetAutoStartTaskExecutablePathForThisUser(_Out_writes_z_(cchBuffer) WCHAR* buffer, DWORD cchBuffer) = 0;
    };

    MIDL_INTERFACE("D00F73FF-A1C7-4091-8CB6-D90991DD40CB")
    IHutaoNative : public IUnknown
    {
        virtual HRESULT __stdcall MakeLoopbackSupport(IHutaoNativeLoopbackSupport** ppv) = 0;
        virtual HRESULT __stdcall MakeRegistryNotification(PCWSTR keyPath, IHutaoNativeRegistryNotification** ppv) = 0;
        virtual HRESULT __stdcall MakeWindowSubclass(HWND hWnd, HutaoNativeWindowSubclassCallback callback, GCHandle userData, IHutaoNativeWindowSubclass** ppv) = 0;
        virtual HRESULT __stdcall MakeWindowNonRude(HWND hWnd, IHutaoNativeWindowNonRude** ppv) = 0;
    };

    MIDL_INTERFACE("1920EFA1-9953-4260-AFB1-35B1672758C1")
    IHutaoNativeDeviceCapabilities : public IUnknown
    {
        virtual HRESULT __stdcall GetPrimaryScreenVerticalRefreshRate(int* refreshRate) = 0;
    };

    MIDL_INTERFACE("F90535D7-AFF6-4008-BA8C-15C47FC9660D")
    IHutaoNativePhysicalDrive : public IUnknown
    {
        virtual HRESULT __stdcall IsPathOnSolidStateDrive(PCWSTR root, BOOL* isSSD) = 0;
    };

    MIDL_INTERFACE("D8E6C944-C964-4909-8BFF-901C40670DFF")
    IHutaoNativeLogicalDrive : public IUnknown
    {
        virtual HRESULT __stdcall GetDiskFreeSpace(PCWSTR path, long long* bytes) = 0;
    };

    MIDL_INTERFACE("338487EE-9592-4171-89DD-1E6B9EDB2C8E")
    IHutaoNative2 : public IUnknown
    {
        virtual HRESULT __stdcall MakeDeviceCapabilities(IHutaoNativeDeviceCapabilities** ppv) = 0;
        virtual HRESULT __stdcall MakePhysicalDrive(IHutaoNativePhysicalDrive** ppv) = 0;
        virtual HRESULT __stdcall MakeLogicalDrive(IHutaoNativeLogicalDrive** ppv) = 0;
    };

    MIDL_INTERFACE("8628902F-835C-4293-8580-794EC9BCCB98")
    IHutaoNativeInputLowLevelKeyboardSource : public IUnknown
    {
        virtual HRESULT __stdcall Attach(HutaoNativeInputLowLevelKeyboardSourceCallback callback) = 0;
        virtual HRESULT __stdcall Detach(HutaoNativeInputLowLevelKeyboardSourceCallback callback) = 0;
    };

    MIDL_INTERFACE("135FACE1-3184-4D12-B4D0-21FFB6A88D25")
    IHutaoNative3 : public IUnknown
    {
        virtual HRESULT __stdcall MakeInputLowLevelKeyboardSource(IHutaoNativeInputLowLevelKeyboardSource** ppv) = 0;
    };

    MIDL_INTERFACE("FDD58117-0C7F-44D8-A7A2-8B1766474A93")
    IHutaoNativeFileSystem : public IUnknown
    {
        virtual HRESULT __stdcall RenameItem(PCWSTR filePath, PCWSTR newName) = 0;
        virtual HRESULT __stdcall RenameItemWithOptions(PCWSTR filePath, PCWSTR newName, long flags) = 0;
        virtual HRESULT __stdcall MoveItem(PCWSTR oldPath, PCWSTR newFolder) = 0;
        virtual HRESULT __stdcall MoveItemWithOptions(PCWSTR oldPath, PCWSTR newFolder, long flags) = 0;
        virtual HRESULT __stdcall MoveItemWithName(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name) = 0;
        virtual HRESULT __stdcall MoveItemWithNameAndOptions(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags) = 0;
        virtual HRESULT __stdcall CopyItem(PCWSTR oldPath, PCWSTR newFolder) = 0;
        virtual HRESULT __stdcall CopyItemWithOptions(PCWSTR oldPath, PCWSTR newFolder, long flags) = 0;
        virtual HRESULT __stdcall CopyItemWithName(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name) = 0;
        virtual HRESULT __stdcall CopyItemWithNameAndOptions(PCWSTR oldPath, PCWSTR newFolder, PCWSTR name, long flags) = 0;
        virtual HRESULT __stdcall DeleteItem(PCWSTR filePath) = 0;
        virtual HRESULT __stdcall DeleteItemWithOptions(PCWSTR filePath, long flags) = 0;
    };

    MIDL_INTERFACE("62616943-38E6-4BBB-84D1-DAB847CB2145")
    IHutaoNativeFileSystem2 : public IUnknown
    {
        virtual HRESULT __stdcall CreateLink(PCWSTR fileLocation, PCWSTR arguments, PCWSTR iconLocation, PCWSTR fileName) = 0;
    };

    MIDL_INTERFACE("6DBCFC5C-2555-44DB-AF9D-2A2628CF726E")
    IHutaoNativeFileSystem3 : public IUnknown
    {
        virtual HRESULT __stdcall PickFile(HWND hwnd, PCWSTR title, PCWSTR defaultFileName, PCWSTR fileFilterName, PCWSTR fileFilterType, BOOL* picked, IHutaoString** path) = 0;
        virtual HRESULT __stdcall SaveFile(HWND hwnd, PCWSTR title, PCWSTR defaultFileName, PCWSTR fileFilterName, PCWSTR fileFilterType, BOOL* picked, IHutaoString** path) = 0;
        virtual HRESULT __stdcall PickFolder(HWND hwnd, PCWSTR title, BOOL* picked, IHutaoString** path) = 0;
    };

    MIDL_INTERFACE("FB4825F4-3A7F-47A1-8923-32933CB7DE92")
    IHutaoNativeFileSystem4 : public IUnknown
    {
        virtual HRESULT __stdcall CopyFileAllowDecryptedDestination(PCWSTR existingFileName, PCWSTR newFileName, BOOL overwrite) = 0;
    };

    MIDL_INTERFACE("E8F9A1B2-C3D4-5678-9ABC-DEF012345678")
    IHutaoNativeFileSystem5 : public IUnknown
    {
        virtual HRESULT __stdcall ResolveLink(PCWSTR lnkPath, IHutaoString** targetPath) = 0;
    };

    MIDL_INTERFACE("6B2C8D91-4A3F-4E7B-B1C5-9F0E2D3A4B8C")
    IHutaoNativeFileSystem6 : public IUnknown
    {
        virtual HRESULT __stdcall CreateLinkWithAppUserModelId(PCWSTR fileLocation, PCWSTR arguments, PCWSTR iconLocation, PCWSTR fileName, PCWSTR appUserModelId) = 0;
    };

    MIDL_INTERFACE("27942FBE-322F-4157-9B8C-A38FDB827B05")
    IHutaoNative4 : public IUnknown
    {
        virtual HRESULT __stdcall MakeFileSystem(IHutaoNativeFileSystem** ppv) = 0;
    };

    MIDL_INTERFACE("C2203FA4-BB97-47E0-8F72-C96879E4CB11")
    IHutaoNativeNotifyIcon : public IUnknown
    {
        virtual HRESULT __stdcall Create(HutaoNativeNotifyIconCallback callback, GCHandle userData, PCWSTR tip) = 0;
        virtual HRESULT __stdcall Recreate(PCWSTR tip) = 0;
        virtual HRESULT __stdcall Destroy() = 0;
        virtual HRESULT __stdcall IsPromoted(BOOL* promoted) = 0;
    };

    MIDL_INTERFACE("7B4D20F1-4DAD-492E-8485-B4701A2ED19B")
    IHutaoNative5 : public IUnknown
    {
        virtual HRESULT __stdcall MakeNotifyIcon(PCWSTR iconPath, GUID* id, IHutaoNativeNotifyIcon** ppv) = 0;
    };

    MIDL_INTERFACE("8C776674-9910-4721-A764-97BDB791F719")
    IHutaoNativeHotKeyAction : public IUnknown
    {
        virtual HRESULT __stdcall Update(int modifiers, uint vk) = 0;
        virtual HRESULT __stdcall GetIsEnabled(BOOL* isEnabled) = 0;
        virtual HRESULT __stdcall SetIsEnabled(BOOL isEnabled) = 0;
    };

    MIDL_INTERFACE("B68CABFA-C55A-49FA-8C51-21615C594E2B")
    IHutaoNative6 : public IUnknown
    {
        virtual HRESULT __stdcall MakeHotKeyAction(HutaoNativeHotKeyActionKind kind, HutaoNativeHotKeyActionCallback callback, GCHandle userData, IHutaoNativeHotKeyAction** ppv) = 0;
    };

    MIDL_INTERFACE("13A2B1A2-03CB-46E1-AED5-6AFEA2DFFB39")
    IHutaoNativeProcess : public IUnknown
    {
        virtual HRESULT __stdcall Start() = 0;
        virtual HRESULT __stdcall ResumeMainThread() = 0;
        virtual HRESULT __stdcall WaitForExit() = 0;
        virtual HRESULT __stdcall Kill() = 0;
        virtual HRESULT __stdcall GetId(uint* id) = 0;
        virtual HRESULT __stdcall GetProcessHandle(long long* hProcess) = 0;
        virtual HRESULT __stdcall GetMainWindowHandle(long long* hWnd) = 0;
        virtual HRESULT __stdcall GetExitCodeProcess(BOOL* isRunning, uint* exitCode) = 0;
    };

    MIDL_INTERFACE("B7A49A20-D9E2-43FD-9637-E80190443ABE")
    IHutaoNative7 : public IUnknown
    {
        virtual HRESULT __stdcall MakeProcess(HutaoNativeProcessStartInfo info, IHutaoNativeProcess** ppv) = 0;
    };
}


