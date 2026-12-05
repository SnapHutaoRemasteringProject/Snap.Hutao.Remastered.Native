#include "pch.h"
#include "HutaoNativeNotifyIcon.h"

#include <winrt/Microsoft.UI.Windowing.h>
#include <winrt/Windows.Foundation.Metadata.h>

namespace hutao
{
    namespace
    {
        constexpr PCWSTR WINDOW_CLASS_NAME = L"SnapHutaoNotifyIconMessageWindowClass";
        constexpr UINT NOTIFY_ICON_CALLBACK_MESSAGE = WM_APP + 1;
        constexpr UINT TIMER_ID = 1;

        void InitializePromotionTracking(const GUID& id, wil::unique_hkey& key)
        {
            wchar_t guidString[64]{};
            if (StringFromGUID2(id, guidString, ARRAYSIZE(guidString)) == 0)
            {
                return;
            }

            wil::unique_hkey root;
            if (FAILED(wil::reg::open_unique_key_nothrow(
                HKEY_CURRENT_USER,
                L"Control Panel\\NotifyIconSettings",
                root)))
            {
                return;
            }

            for (DWORD index = 0;; ++index)
            {
                wchar_t subKeyName[256]{};
                DWORD cchSubKeyName = ARRAYSIZE(subKeyName);
                if (RegEnumKeyExW(root.get(), index, subKeyName, &cchSubKeyName, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
                {
                    break;
                }

                wil::unique_hkey subKey;
                if (FAILED(wil::reg::open_unique_key_nothrow(root.get(), subKeyName, subKey)))
                {
                    continue;
                }

                wil::unique_cotaskmem_string iconPath;
                if (FAILED(wil::reg::get_value_string_nothrow(subKey.get(), L"IconPath", iconPath)))
                {
                    continue;
                }

                if (iconPath && _wcsicmp(guidString, iconPath.get()) == 0)
                {
                    key = std::move(subKey);
                    return;
                }
            }
        }
    }

    UINT HutaoNativeNotifyIcon::TaskbarCreatedMessage()
    {
        static const UINT message = RegisterWindowMessageW(L"TaskbarCreated");
        return message;
    }

    UINT HutaoNativeNotifyIcon::NotifyIconCallbackMessage()
    {
        return NOTIFY_ICON_CALLBACK_MESSAGE;
    }

    ATOM HutaoNativeNotifyIcon::EnsureWindowClass()
    {
        WNDCLASSW windowClass{};
        windowClass.style = CS_DBLCLKS;
        windowClass.lpfnWndProc = &HutaoNativeNotifyIcon::WindowProcedure;
        windowClass.hInstance = nullptr;
        windowClass.lpszClassName = WINDOW_CLASS_NAME;

        const ATOM result = RegisterClassW(&windowClass);
        if (!result && GetLastError() == ERROR_CLASS_ALREADY_EXISTS)
        {
            return 1;
        }

        return result;
    }

    HutaoNativeNotifyIcon::HutaoNativeNotifyIcon(PCWSTR iconPath, const GUID& id, HRESULT* result)
        : m_id(id)
        , m_iconPath(iconPath ? iconPath : L"")
    {
        *result = S_OK;

        m_icon.reset(static_cast<HICON>(LoadImageW(
            nullptr,
            m_iconPath.c_str(),
            IMAGE_ICON,
            0,
            0,
            LR_LOADFROMFILE | LR_DEFAULTSIZE)));

        if (!m_icon)
        {
            *result = HRESULT_FROM_WIN32(GetLastError());
            return;
        }

        InitializePromotionTracking(id, m_iconSettingsKey);
    }

    HutaoNativeNotifyIcon::~HutaoNativeNotifyIcon()
    {
        Destroy();
    }

    HRESULT HutaoNativeNotifyIcon::DeleteIcon(const GUID& id)
    {
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.uFlags = NIF_GUID;
        data.guidItem = id;

        if (Shell_NotifyIconW(NIM_DELETE, &data))
        {
            return S_OK;
        }

        // Shell_NotifyIconW(NIM_DELETE) reports E_FAIL when the icon does not exist,
        // and ERROR_TIMEOUT while the shell is shutting down.
        const DWORD error = GetLastError();
        if (error == ERROR_SUCCESS || error == ERROR_TIMEOUT || error == static_cast<DWORD>(E_FAIL))
        {
            return S_OK;
        }

        RETURN_WIN32_MSG(error, "Failed to delete notify icon.");
    }

    HRESULT HutaoNativeNotifyIcon::AddIcon(const GUID& id, HWND hWnd, HICON icon, PCWSTR tip)
    {
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.hWnd = hWnd;
        data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_STATE | NIF_GUID;
        data.uCallbackMessage = NotifyIconCallbackMessage();
        data.hIcon = icon;
        data.dwStateMask = NIS_HIDDEN;
        data.guidItem = id;
        if (tip)
        {
            wcscpy_s(data.szTip, tip);
        }

        if (!Shell_NotifyIconW(NIM_ADD, &data))
        {
            RETURN_LAST_ERROR_MSG("Failed to add notify icon.");
        }

        return S_OK;
    }

    HRESULT HutaoNativeNotifyIcon::SetVersion(const GUID& id)
    {
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.uFlags = NIF_GUID;
        data.uVersion = NOTIFYICON_VERSION_4;
        data.guidItem = id;

        if (!Shell_NotifyIconW(NIM_SETVERSION, &data))
        {
            RETURN_LAST_ERROR_MSG("Failed to set notify icon version.");
        }

        return S_OK;
    }

    HRESULT __stdcall HutaoNativeNotifyIcon::Create(HutaoNativeNotifyIconCallback callback, GCHandle userData, PCWSTR tip)
    {
        if (m_created)
        {
            return HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS);
        }

        if (!EnsureWindowClass())
        {
            RETURN_LAST_ERROR_MSG("Failed to register notify icon window class.");
        }

        m_windowClass = 1;
        m_callback = callback;
        m_userData = userData;

        m_hWnd = CreateWindowExW(
            0,
            WINDOW_CLASS_NAME,
            L"SnapHutaoNotifyIconMessageWindow",
            0,
            0,
            0,
            0,
            0,
            nullptr,
            nullptr,
            nullptr,
            this);

        if (!m_hWnd)
        {
            RETURN_LAST_ERROR_MSG("Failed to create notify icon message window.");
        }

        SetWindowLongPtrW(m_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

        m_created = true;
        RETURN_IF_FAILED(RecreateCore(tip));
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeNotifyIcon::Recreate(PCWSTR tip)
    {
        RETURN_HR_IF(HRESULT_FROM_WIN32(ERROR_NOT_FOUND), !m_created);
        RETURN_IF_FAILED(RecreateCore(tip));
        return S_OK;
    }

    HRESULT HutaoNativeNotifyIcon::RecreateCore(PCWSTR tip)
    {
        RETURN_IF_FAILED(DeleteIcon(m_id));
        RETURN_IF_FAILED(AddIcon(m_id, m_hWnd, m_icon.get(), tip));
        RETURN_IF_FAILED(SetVersion(m_id));
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeNotifyIcon::Destroy()
    {
        RETURN_IF_FAILED(DeleteIcon(m_id));

        if (m_hWnd && IsWindow(m_hWnd) && !DestroyWindow(m_hWnd))
        {
            RETURN_LAST_ERROR_MSG("Failed to destroy notify icon message window.");
        }
        m_hWnd = nullptr;

        if (m_windowClass)
        {
            UnregisterClassW(WINDOW_CLASS_NAME, nullptr);
            m_windowClass = 0;
        }

        m_created = false;
        return S_OK;
    }

    void HutaoNativeNotifyIcon::OnNotifyIconMessage(WPARAM wParam, LPARAM lParam)
    {
        if (!m_callback)
        {
            return;
        }

        if (static_cast<UINT>(lParam) == WM_CONTEXTMENU)
        {
            RECT rect{};
            POINT point{};
            GetCursorPos(&point);
            NOTIFYICONIDENTIFIER identifier{ sizeof(identifier), nullptr, 0, m_id };
            if (FAILED(Shell_NotifyIconGetRect(&identifier, &rect)))
            {
                rect = { point.x - 8, point.y - 8, point.x + 8, point.y + 8 };
            }

            m_callback(HutaoNativeNotifyIconCallbackKind::ContextMenu, rect, point, m_userData);
            return;
        }

        if (static_cast<UINT>(lParam) == WM_LBUTTONDOWN)
        {
            m_doubleClick = false;
            m_lastPointPacked = static_cast<DWORD>(wParam);
            SetTimer(m_hWnd, TIMER_ID, GetDoubleClickTime(), nullptr);
            return;
        }

        if (static_cast<UINT>(lParam) == WM_LBUTTONDBLCLK)
        {
            m_doubleClick = true;
            KillTimer(m_hWnd, TIMER_ID);

            RECT rect{};
            NOTIFYICONIDENTIFIER identifier{ sizeof(identifier), nullptr, 0, m_id };
            if (FAILED(Shell_NotifyIconGetRect(&identifier, &rect)))
            {
                POINT point{};
                GetCursorPos(&point);
                rect = { point.x - 8, point.y - 8, point.x + 8, point.y + 8 };
            }

            POINT point{ static_cast<short>(LOWORD(m_lastPointPacked)), static_cast<short>(HIWORD(m_lastPointPacked)) };
            m_callback(HutaoNativeNotifyIconCallbackKind::LeftButtonDoubleClick, rect, point, m_userData);
        }
    }

    LRESULT CALLBACK HutaoNativeNotifyIcon::WindowProcedure(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        auto* self = reinterpret_cast<HutaoNativeNotifyIcon*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));

        if (!self)
        {
            return DefWindowProcW(hWnd, message, wParam, lParam);
        }

        if (message == TaskbarCreatedMessage())
        {
            if (self->m_created && self->m_callback)
            {
                self->m_callback(HutaoNativeNotifyIconCallbackKind::TaskbarCreated, {}, {}, self->m_userData);
            }

            return DefWindowProcW(hWnd, message, wParam, lParam);
        }

        if (message == NotifyIconCallbackMessage())
        {
            self->OnNotifyIconMessage(wParam, lParam);
            return DefWindowProcW(hWnd, message, wParam, lParam);
        }

        if (message == WM_TIMER && wParam == TIMER_ID)
        {
            KillTimer(hWnd, TIMER_ID);
            if (!self->m_doubleClick && self->m_callback)
            {
                RECT rect{};
                NOTIFYICONIDENTIFIER identifier{ sizeof(identifier), nullptr, 0, self->m_id };
                if (FAILED(Shell_NotifyIconGetRect(&identifier, &rect)))
                {
                    POINT point{};
                    GetCursorPos(&point);
                    rect = { point.x - 8, point.y - 8, point.x + 8, point.y + 8 };
                }

                POINT point{ static_cast<short>(LOWORD(self->m_lastPointPacked)), static_cast<short>(HIWORD(self->m_lastPointPacked)) };
                self->m_callback(HutaoNativeNotifyIconCallbackKind::LeftButtonDown, rect, point, self->m_userData);
            }

            return 0;
        }

        return DefWindowProcW(hWnd, message, wParam, lParam);
    }

    HRESULT __stdcall HutaoNativeNotifyIcon::IsPromoted(BOOL* promoted)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, promoted, "The argument 'promoted' must not be null.");
        *promoted = FALSE;

        if (m_iconSettingsKey)
        {
            DWORD value = 0;
            DWORD size = sizeof(value);
            const LONG result = RegGetValueW(
                m_iconSettingsKey.get(),
                nullptr,
                L"IsPromoted",
                RRF_RT_REG_DWORD,
                nullptr,
                &value,
                &size);

            if (result == ERROR_SUCCESS)
            {
                *promoted = value ? TRUE : FALSE;
                return S_OK;
            }

            if (result == ERROR_FILE_NOT_FOUND)
            {
                return S_OK;
            }

            RETURN_WIN32_MSG(result, "Failed to get the IsPromoted registry value.");
        }

        NOTIFYICONIDENTIFIER identifier{ sizeof(identifier), nullptr, 0, m_id };
        RECT iconRect{};
        const HRESULT rectResult = Shell_NotifyIconGetRect(&identifier, &iconRect);
        if (rectResult == E_FAIL)
        {
            return S_OK;
        }
        RETURN_IF_FAILED_MSG(rectResult, "Failed to get icon rect.");

        try
        {
            if (winrt::Windows::Foundation::Metadata::ApiInformation::IsTypePresent(L"Microsoft.UI.Windowing.DisplayArea"))
            {
                const auto displayArea = winrt::Microsoft::UI::Windowing::DisplayArea::Primary();
                const auto workArea = displayArea.WorkArea();
                const RECT displayRect{ workArea.X, workArea.Y, workArea.X + workArea.Width, workArea.Y + workArea.Height };
                RECT intersection{};
                *promoted = IntersectRect(&intersection, &displayRect, &iconRect) ? TRUE : FALSE;
                return S_OK;
            }
        }
        catch (const winrt::hresult_error& error)
        {
            return error.code();
        }

        const HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
        RETURN_LAST_ERROR_IF_MSG(!tray, "Failed to find window: 'Shell_TrayWnd'.");

        const HWND notify = FindWindowExW(tray, nullptr, L"TrayNotifyWnd", nullptr);
        RETURN_LAST_ERROR_IF_MSG(!notify, "Failed to find window: 'TrayNotifyWnd'.");

        const HWND button = FindWindowExW(notify, nullptr, L"Button", nullptr);
        if (!button)
        {
            const DWORD error = GetLastError();
            if (error)
            {
                RETURN_WIN32_MSG(error, "Failed to find window: 'Button'.");
            }

            *promoted = TRUE;
            return S_OK;
        }

        RECT buttonRect{};
        RETURN_LAST_ERROR_IF_MSG(!GetWindowRect(button, &buttonRect), "Failed to get window rect.");
        *promoted = EqualRect(&buttonRect, &iconRect) ? FALSE : TRUE;
        return S_OK;
    }
}
