#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeHotKeyAction : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeHotKeyAction>
    {
    public:
        HutaoNativeHotKeyAction(
            HutaoNativeHotKeyActionKind kind,
            HutaoNativeHotKeyActionCallback callback,
            GCHandle userData,
            HRESULT* result);
        ~HutaoNativeHotKeyAction() override;

        HRESULT __stdcall Update(int modifiers, uint vk) override;
        HRESULT __stdcall GetIsEnabled(BOOL* isEnabled) override;
        HRESULT __stdcall SetIsEnabled(BOOL isEnabled) override;

    private:
        static ATOM EnsureWindowClass();
        static LRESULT CALLBACK WindowProcedure(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

        [[nodiscard]] bool HasHotKey() const;
        [[nodiscard]] bool EnsureRegistered();
        void UnregisterIfRegistered();

        void StartAction();
        void StopAction();
        void SimulateMouseClick();
        void SimulateKeyPress();

        const HutaoNativeHotKeyActionKind m_kind;
        const HutaoNativeHotKeyActionCallback m_callback;
        const GCHandle m_userData;
        const ATOM m_hotKeyId;

        std::atomic<bool> m_running{ false };
        std::atomic<bool> m_enabled{ false };
        std::atomic<bool> m_registered{ false };
        std::mutex m_threadLock;
        std::thread m_thread;
        UINT m_modifiers{ 0 };
        UINT m_virtualKey{ 0 };
        HWND m_hWnd{ nullptr };
    };
}
