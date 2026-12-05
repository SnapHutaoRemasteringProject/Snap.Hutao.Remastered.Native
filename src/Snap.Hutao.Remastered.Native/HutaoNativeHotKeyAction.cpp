#include "pch.h"
#include "HutaoNativeHotKeyAction.h"

#include "HotKeyCallbackManager.h"

#include <chrono>
#include <cstdlib>
#include <thread>

namespace hutao
{
    namespace
    {
        constexpr PCWSTR WINDOW_CLASS_NAME = L"SnapHutaoHotKeyMessageWindowClass";
        constexpr UINT WM_HOTKEY_MESSAGE = WM_HOTKEY;
    }

    ATOM HutaoNativeHotKeyAction::EnsureWindowClass()
    {
        static const ATOM atom = []() -> ATOM
        {
            WNDCLASSW windowClass{};
            windowClass.style = 0;
            windowClass.lpfnWndProc = &HutaoNativeHotKeyAction::WindowProcedure;
            windowClass.hInstance = nullptr;
            windowClass.lpszClassName = WINDOW_CLASS_NAME;

            const ATOM result = RegisterClassW(&windowClass);
            if (!result && GetLastError() == ERROR_CLASS_ALREADY_EXISTS)
            {
                return 1;
            }

            return result;
        }();

        return atom;
    }

    HutaoNativeHotKeyAction::HutaoNativeHotKeyAction(
        HutaoNativeHotKeyActionKind kind,
        HutaoNativeHotKeyActionCallback callback,
        GCHandle userData,
        HRESULT* result)
        : m_kind(kind)
        , m_callback(callback)
        , m_userData(userData)
        , m_hotKeyId(GlobalAddAtomW(kind == HutaoNativeHotKeyActionKind::MouseClickRepeatForever
            ? L"HutaoNativeHotKeyActionKind::MouseClickRepeatForever"
            : L"HutaoNativeHotKeyActionKind::KeyPressRepeatForever"))
    {
        *result = S_OK;

        if (kind != HutaoNativeHotKeyActionKind::MouseClickRepeatForever &&
            kind != HutaoNativeHotKeyActionKind::KeyPressRepeatForever)
        {
            *result = HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
            return;
        }

        if (!EnsureWindowClass())
        {
            *result = HRESULT_FROM_WIN32(GetLastError());
            return;
        }

        m_hWnd = CreateWindowExW(
            0,
            WINDOW_CLASS_NAME,
            L"SnapHutaoHotKeyMessageWindow",
            0,
            0,
            0,
            0,
            0,
            HWND_MESSAGE,
            nullptr,
            nullptr,
            this);

        if (!m_hWnd)
        {
            *result = HRESULT_FROM_WIN32(GetLastError());
            return;
        }

        if (!m_hotKeyId)
        {
            *result = HRESULT_FROM_WIN32(GetLastError());
            return;
        }

        SetWindowLongPtrW(m_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    }

    HutaoNativeHotKeyAction::~HutaoNativeHotKeyAction()
    {
        StopAction();
        UnregisterIfRegistered();

        if (m_hWnd)
        {
            DestroyWindow(m_hWnd);
            m_hWnd = nullptr;
        }

        if (m_hotKeyId)
        {
            GlobalDeleteAtom(m_hotKeyId);
        }
    }

    bool HutaoNativeHotKeyAction::HasHotKey() const
    {
        // 0 is what the managed side sends for "no shortcut assigned"; 255 is
        // VK__none_. Registering either one reserves the 0/0 combination and
        // makes the next action fail with ERROR_HOTKEY_ALREADY_REGISTERED.
        return m_virtualKey != 0 && m_virtualKey != 0xFF;
    }

    bool HutaoNativeHotKeyAction::EnsureRegistered()
    {
        if (m_registered || !m_hWnd || !HasHotKey())
        {
            return true;
        }

        if (!RegisterHotKey(m_hWnd, m_hotKeyId, m_modifiers, m_virtualKey))
        {
            return false;
        }

        m_registered = true;
        return true;
    }

    void HutaoNativeHotKeyAction::UnregisterIfRegistered()
    {
        if (m_hWnd && m_registered)
        {
            UnregisterHotKey(m_hWnd, m_hotKeyId);
        }

        m_registered = false;
    }

    HRESULT __stdcall HutaoNativeHotKeyAction::Update(int modifiers, uint vk)
    {
        StopAction();
        UnregisterIfRegistered();

        m_modifiers = static_cast<UINT>(modifiers);
        m_virtualKey = vk;

        // The original reserves the hot key regardless of the enabled flag;
        // the enabled flag only controls whether WM_HOTKEY performs the action.
        if (!EnsureRegistered())
        {
            RETURN_LAST_ERROR_MSG("Failed to register hot key.");
        }

        return S_OK;
    }

    HRESULT __stdcall HutaoNativeHotKeyAction::GetIsEnabled(BOOL* isEnabled)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, isEnabled, "The argument 'isEnabled' must not be null.");
        *isEnabled = m_enabled ? TRUE : FALSE;
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeHotKeyAction::SetIsEnabled(BOOL isEnabled)
    {
        m_enabled = isEnabled != FALSE;
        return S_OK;
    }

    LRESULT CALLBACK HutaoNativeHotKeyAction::WindowProcedure(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        auto* self = reinterpret_cast<HutaoNativeHotKeyAction*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
        if (self && message == WM_HOTKEY_MESSAGE && wParam == self->m_hotKeyId)
        {
            if (!InvokeHotKeyBeforeSwitchCallback() || !self->m_enabled)
            {
                return 0;
            }

            const bool wasRunning = self->m_running;
            if (wasRunning)
            {
                self->StopAction();
            }
            else
            {
                self->StartAction();
            }

            if (self->m_callback)
            {
                self->m_callback(wasRunning ? FALSE : TRUE, self->m_userData);
            }

            return 0;
        }

        return DefWindowProcW(hWnd, message, wParam, lParam);
    }

    void HutaoNativeHotKeyAction::StartAction()
    {
        std::lock_guard lock(m_threadLock);
        if (m_running)
        {
            return;
        }

        m_running = true;
        m_thread = std::thread([this]()
        {
            srand(static_cast<unsigned>(time(nullptr)));
            while (m_running)
            {
                if (m_kind == HutaoNativeHotKeyActionKind::MouseClickRepeatForever)
                {
                    SimulateMouseClick();
                }
                else
                {
                    SimulateKeyPress();
                }

                const int delay = rand() % 51 + 100;
                std::this_thread::sleep_for(std::chrono::milliseconds(delay));
            }
        });
    }

    void HutaoNativeHotKeyAction::StopAction()
    {
        std::thread thread;
        {
            std::lock_guard lock(m_threadLock);
            if (!m_running)
            {
                return;
            }

            m_running = false;
            thread = std::move(m_thread);
        }

        if (thread.joinable())
        {
            thread.join();
        }
    }

    void HutaoNativeHotKeyAction::SimulateMouseClick()
    {
        INPUT inputs[2]{};
        inputs[0].type = INPUT_MOUSE;
        inputs[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
        inputs[1].type = INPUT_MOUSE;
        inputs[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;

        if (!SendInput(ARRAYSIZE(inputs), inputs, sizeof(INPUT)) && GetLastError() == ERROR_ACCESS_DENIED)
        {
            m_running = false;
        }
    }

    void HutaoNativeHotKeyAction::SimulateKeyPress()
    {
        INPUT inputs[2]{};
        inputs[0].type = INPUT_KEYBOARD;
        inputs[0].ki.wVk = 'F';
        inputs[1].type = INPUT_KEYBOARD;
        inputs[1].ki.wVk = 'F';
        inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;

        if (!SendInput(ARRAYSIZE(inputs), inputs, sizeof(INPUT)) && GetLastError() == ERROR_ACCESS_DENIED)
        {
            m_running = false;
        }
    }
}
