#pragma once

#include "pch.h"
#include "dllmain.h"
#include "Theme.h"

namespace hutao
{
    struct CCoreServiceAbi;
    struct DXamlCoreAbi;
    struct FrameworkThemingAbi;

    using DXamlInstanceStorageGetValueFunc = HRESULT(__stdcall*)(DXamlCoreAbi** ppXamlCore);
    using FrameworkThemingOnThemeChangedFunc = HRESULT(__stdcall*)(FrameworkThemingAbi* theming, BOOL forceUpdate);

}

DLL_EXPORT HRESULT __stdcall FrameworkThemingSetTheme(hutao::Theme theme);
