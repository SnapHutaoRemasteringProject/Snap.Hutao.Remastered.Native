#include "pch.h"
#include "HutaoNativeWindowSubclass.h"

#include <CommCtrl.h>
#include <dwmapi.h>

#pragma comment(lib, "Comctl32.lib")
#pragma comment(lib, "dwmapi.lib")

namespace hutao
{
    namespace
    {
        constexpr UINT_PTR WINDOW_SUBCLASS_ID = 0x65;
    }

    UINT HutaoNativeWindowSubclass::TaskbarButtonCreatedMessage()
    {
        static const UINT message = RegisterWindowMessageW(L"TaskbarButtonCreated");
        return message;
    }

    HutaoNativeWindowSubclass::HutaoNativeWindowSubclass(
        HWND hWnd,
        HutaoNativeWindowSubclassCallback callback,
        GCHandle userData)
        : m_hWnd(hWnd)
        , m_callback(callback)
        , m_userData(userData)
    {
    }

    HutaoNativeWindowSubclass::~HutaoNativeWindowSubclass()
    {
        if (m_attached)
        {
            Detach();
        }
    }

    LRESULT CALLBACK HutaoNativeWindowSubclass::SubclassProcedure(
        HWND hWnd,
        UINT uMsg,
        WPARAM wParam,
        LPARAM lParam,
        UINT_PTR,
        DWORD_PTR dwRefData)
    {
        auto* self = reinterpret_cast<HutaoNativeWindowSubclass*>(dwRefData);
        if (!self)
        {
            return 0;
        }

        if (uMsg == TaskbarButtonCreatedMessage())
        {
            self->m_isTaskbarButtonCreated = true;
        }

        if (uMsg == WM_PAINT)
        {
            if (self->m_isCompositionEnabled)
            {
                const HRESULT hr = DwmFlush();
                if (hr != HRESULT_FROM_WIN32(ERROR_TIMEOUT) &&
                    hr != HRESULT_FROM_WIN32(ERROR_BUSY) &&
                    hr != S_OK)
                {
                    LOG_HR_MSG(hr, "Failed to perform DwmFlush in WM_PAINT");
                }
            }

            return DefSubclassProc(hWnd, uMsg, wParam, lParam);
        }

        if (self->m_callback)
        {
            LRESULT result = 0;
            if (!self->m_callback(hWnd, uMsg, wParam, lParam, self->m_userData, &result))
            {
                return result;
            }
        }

        return DefSubclassProc(hWnd, uMsg, wParam, lParam);
    }

    HRESULT __stdcall HutaoNativeWindowSubclass::Attach()
    {
        RETURN_IF_FAILED_MSG(DwmIsCompositionEnabled(&m_isCompositionEnabled),
            "Failed to determine whether desktop composition is enabled.");

        if (!SetWindowSubclass(m_hWnd, &SubclassProcedure, WINDOW_SUBCLASS_ID, reinterpret_cast<DWORD_PTR>(this)))
        {
            RETURN_HR_MSG(E_FAIL, "Failed to set window subclass.");
        }

        m_attached = true;
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeWindowSubclass::Detach()
    {
        if (!m_attached)
        {
            return S_OK;
        }

        if (IsWindow(m_hWnd) && !RemoveWindowSubclass(m_hWnd, &SubclassProcedure, WINDOW_SUBCLASS_ID))
        {
            RETURN_HR_MSG(E_FAIL, "Failed to remove window subclass.");
        }

        m_attached = false;
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeWindowSubclass::InitializeTaskbarProgress()
    {
        RETURN_HR_IF_MSG(HRESULT_FROM_WIN32(ERROR_NOT_READY), !m_attached,
            "Window subclass is not attached.");

        m_taskbarList.reset();
        RETURN_IF_FAILED_MSG(
            CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(m_taskbarList.put())),
            "Failed to create TaskbarList.");
        RETURN_IF_FAILED_MSG(m_taskbarList->HrInit(), "Failed to initialize TaskbarList.");
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeWindowSubclass::SetTaskbarProgress(UINT32 flags, ULONGLONG value, ULONGLONG maximum)
    {
        RETURN_HR_IF_MSG(HRESULT_FROM_WIN32(ERROR_NOT_READY), !m_taskbarList,
            "Taskbar button not created.");

        RETURN_IF_FAILED_MSG(
            m_taskbarList->SetProgressState(m_hWnd, static_cast<TBPFLAG>(flags)),
            "Failed to set progress state.");

        if ((flags & TBPF_INDETERMINATE) != 0)
        {
            return S_OK;
        }

        RETURN_IF_FAILED_MSG(
            m_taskbarList->SetProgressValue(m_hWnd, value, maximum),
            "Failed to set progress value.");
        return S_OK;
    }
}
