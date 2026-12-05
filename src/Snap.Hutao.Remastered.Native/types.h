#pragma once

#include <Windows.h>

namespace hutao
{
    using byte = unsigned char;
    using nint = long long;
    using uint = unsigned long;
    using GCHandle = nint;
    using WIN32_ERROR = unsigned int;

    constexpr HRESULT E_NOT_FOUND_HRESULT = HRESULT_FROM_WIN32(ERROR_NOT_FOUND);

    struct HutaoPrivateWindowsVersion
    {
        UINT major;
        UINT minor;
        UINT build;
        UINT revision;
    };

    enum struct HutaoNativeHotKeyActionKind
    {
        None = 0,
        MouseClickRepeatForever = 1,
        KeyPressRepeatForever = 2,
    };

    enum struct HutaoNativeNotifyIconCallbackKind
    {
        TaskbarCreated = 0,
        ContextMenu = 1,
        LeftButtonDown = 2,
        LeftButtonDoubleClick = 3,
    };

    struct HutaoNativeProcessStartInfo
    {
        PCWSTR ApplicationName;
        PCWSTR CommandLine;
        BOOL InheritHandles;
        long CreationFlags;
        PCWSTR CurrentDirectory;
    };
}
