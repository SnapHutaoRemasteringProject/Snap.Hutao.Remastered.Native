#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeNotifyIcon : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeNotifyIcon>
    {
    public:
        HutaoNativeNotifyIcon(PCWSTR iconPath, const GUID& id, HRESULT* result);
        ~HutaoNativeNotifyIcon() override;

        HRESULT __stdcall Create(HutaoNativeNotifyIconCallback callback, GCHandle userData, PCWSTR tip) override;
        HRESULT __stdcall Recreate(PCWSTR tip) override;
        HRESULT __stdcall Destroy() override;
        HRESULT __stdcall IsPromoted(BOOL* promoted) override;

    private:
        static UINT TaskbarCreatedMessage();
        static UINT NotifyIconCallbackMessage();
        static LRESULT CALLBACK WindowProcedure(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

        static ATOM EnsureWindowClass();
        static HRESULT DeleteIcon(const GUID& id);
        static HRESULT AddIcon(const GUID& id, HWND hWnd, HICON icon, PCWSTR tip);
        static HRESULT SetVersion(const GUID& id);

        HRESULT RecreateCore(PCWSTR tip);
        void OnNotifyIconMessage(WPARAM wParam, LPARAM lParam);

        const GUID m_id;
        std::wstring m_iconPath;
        wil::unique_hicon m_icon;
        wil::unique_hkey m_iconSettingsKey;

        HWND m_hWnd{ nullptr };
        ATOM m_windowClass{ 0 };
        std::atomic<bool> m_created{ false };
        std::atomic<bool> m_doubleClick{ false };

        HutaoNativeNotifyIconCallback m_callback{ nullptr };
        GCHandle m_userData{ 0 };
        POINT m_lastPoint{};
        DWORD m_lastPointPacked{ 0 };
    };
}
