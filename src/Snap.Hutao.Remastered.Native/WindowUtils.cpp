#include "pch.h"
#include "WindowUtils.h"

#include <ShellScalingApi.h>
#include <cmath>

#pragma comment(lib, "Shcore.lib")

namespace hutao
{
    HRESULT SwitchToWindow(HWND hWnd)
    {
        if (!IsWindowVisible(hWnd))
        {
            ShowWindow(hWnd, SW_SHOW);
        }

        if (IsIconic(hWnd))
        {
            ShowWindow(hWnd, SW_RESTORE);
        }

        if (!SetForegroundWindow(hWnd))
        {
            FLASHWINFO info{};
            info.cbSize = sizeof(info);
            info.hwnd = hWnd;
            info.dwFlags = FLASHW_TRAY | FLASHW_TIMERNOFG;
            LOG_IF_WIN32_BOOL_FALSE(FlashWindowEx(&info));
        }

        return S_OK;
    }

    HRESULT AddExtendedStyleLayered(HWND hWnd)
    {
        if (!IsWindow(hWnd))
        {
            return S_OK;
        }

        SetLastError(ERROR_SUCCESS);
        const LONG_PTR style = GetWindowLongPtrW(hWnd, GWL_EXSTYLE);
        RETURN_IF_WIN32_ERROR_MSG(GetLastError(), "Failed to get window extended style.");

        SetWindowLongPtrW(hWnd, GWL_EXSTYLE, style | WS_EX_LAYERED);
        RETURN_IF_WIN32_ERROR_MSG(GetLastError(), "Failed to set window extended style.");

        if (!SetWindowPos(hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED))
        {
            const DWORD error = GetLastError();
            if (error == ERROR_INVALID_PARAMETER || error == ERROR_SUCCESS)
            {
                return S_OK;
            }

            RETURN_WIN32_MSG(error, "Failed to update window.");
        }

        return S_OK;
    }

    HRESULT RemoveExtendedStyleLayered(HWND hWnd)
    {
        if (!IsWindow(hWnd))
        {
            return S_OK;
        }

        SetLastError(ERROR_SUCCESS);
        const LONG_PTR style = GetWindowLongPtrW(hWnd, GWL_EXSTYLE);
        RETURN_IF_WIN32_ERROR_MSG(GetLastError(), "Failed to get window extended style.");

        SetWindowLongPtrW(hWnd, GWL_EXSTYLE, style & ~WS_EX_LAYERED);
        RETURN_IF_WIN32_ERROR_MSG(GetLastError(), "Failed to set window extended style.");

        RETURN_IF_WIN32_BOOL_FALSE_MSG(
            SetWindowPos(hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED),
            "Failed to update window.");
        return S_OK;
    }

    HRESULT SetLayeredWindowTransparency(HWND hWnd, BYTE opacity)
    {
        if (!IsWindow(hWnd))
        {
            return S_OK;
        }

        RETURN_IF_WIN32_BOOL_FALSE_MSG(
            SetLayeredWindowAttributes(hWnd, RGB(0, 0, 0), opacity, LWA_COLORKEY | LWA_ALPHA),
            "Failed to set layered window transparency.");
        return S_OK;
    }

    HRESULT AddExtendedStyleToolWindow(HWND hWnd)
    {
        if (!IsWindow(hWnd))
        {
            return S_OK;
        }

        SetLastError(ERROR_SUCCESS);
        const LONG_PTR style = GetWindowLongPtrW(hWnd, GWL_EXSTYLE);
        RETURN_IF_WIN32_ERROR_MSG(GetLastError(), "Failed to get window extended style.");

        SetWindowLongPtrW(hWnd, GWL_EXSTYLE, style | WS_EX_TOOLWINDOW);
        RETURN_IF_WIN32_ERROR_MSG(GetLastError(), "Failed to set window extended style.");

        RETURN_IF_WIN32_BOOL_FALSE_MSG(
            SetWindowPos(hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED),
            "Failed to update window.");
        return S_OK;
    }

    HRESULT RemoveStyleOverlappedWindow(HWND hWnd)
    {
        if (!IsWindow(hWnd))
        {
            return S_OK;
        }

        SetLastError(ERROR_SUCCESS);
        const LONG_PTR style = GetWindowLongPtrW(hWnd, GWL_STYLE);
        RETURN_IF_WIN32_ERROR_MSG(GetLastError(), "Failed to get window style.");

        SetWindowLongPtrW(hWnd, GWL_STYLE, style & ~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW));
        RETURN_IF_WIN32_ERROR_MSG(GetLastError(), "Failed to set window style.");

        RETURN_IF_WIN32_BOOL_FALSE_MSG(
            SetWindowPos(hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED),
            "Failed to update window.");
        return S_OK;
    }

    HRESULT GetRasterizationScaleForWindow(HWND hWnd, float* scale)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, scale, "The argument 'scale' must not be null.");

        const UINT dpi = GetDpiForWindow(hWnd);
        RETURN_HR_IF_MSG(E_INVALIDARG, dpi == 0, "Failed to get the window DPI.");

        *scale = std::floor((static_cast<float>(dpi) * 100.0f / 96.0f) + 0.5f) / 100.0f;
        return S_OK;
    }

    HRESULT SetWindowIsEnabled(HWND hWnd, BOOL isEnabled)
    {
        EnableWindow(hWnd, isEnabled);
        return S_OK;
    }

    HRESULT SetWindowOwner(HWND hWnd, HWND owner)
    {
        SetLastError(ERROR_SUCCESS);
        SetWindowLongPtrW(hWnd, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(owner));
        RETURN_IF_WIN32_ERROR_MSG(GetLastError(), "Failed to set window owner.");
        return S_OK;
    }
}

DLL_EXPORT HRESULT __stdcall WindowUtilitiesSwitchToWindow(HWND hWnd)
{
    return hutao::SwitchToWindow(hWnd);
}

DLL_EXPORT HRESULT __stdcall WindowUtilitiesAddExtendedStyleLayered(HWND hWnd)
{
    return hutao::AddExtendedStyleLayered(hWnd);
}

DLL_EXPORT HRESULT __stdcall WindowUtilitiesRemoveExtendedStyleLayered(HWND hWnd)
{
    return hutao::RemoveExtendedStyleLayered(hWnd);
}

DLL_EXPORT HRESULT __stdcall WindowUtilitiesSetLayeredWindowTransparency(HWND hWnd, BYTE opacity)
{
    return hutao::SetLayeredWindowTransparency(hWnd, opacity);
}

DLL_EXPORT HRESULT __stdcall WindowUtilitiesAddExtendedStyleToolWindow(HWND hWnd)
{
    return hutao::AddExtendedStyleToolWindow(hWnd);
}

DLL_EXPORT HRESULT __stdcall WindowUtilitiesRemoveStyleOverlappedWindow(HWND hWnd)
{
    return hutao::RemoveStyleOverlappedWindow(hWnd);
}

DLL_EXPORT HRESULT __stdcall WindowUtilitiesGetRasterizationScaleForWindow(HWND hWnd, float* scale)
{
    return hutao::GetRasterizationScaleForWindow(hWnd, scale);
}

DLL_EXPORT HRESULT __stdcall WindowUtilitiesSetWindowIsEnabled(HWND hWnd, BOOL isEnabled)
{
    return hutao::SetWindowIsEnabled(hWnd, isEnabled);
}

DLL_EXPORT HRESULT __stdcall WindowUtilitiesSetWindowOwner(HWND hWnd, HWND hWndOwner)
{
    return hutao::SetWindowOwner(hWnd, hWndOwner);
}
