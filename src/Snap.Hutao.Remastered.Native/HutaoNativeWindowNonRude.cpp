#include "pch.h"
#include "HutaoNativeWindowNonRude.h"

namespace hutao
{
    HRESULT __stdcall HutaoNativeWindowNonRude::Attach()
    {
        if (m_attached)
        {
            return S_OK;
        }

        if (!SetPropW(m_hWnd, L"NonRudeHWND", reinterpret_cast<HANDLE>(TRUE)))
        {
            RETURN_LAST_ERROR_MSG("Failed to set NonRudeHWND property.");
        }

        m_attached = true;
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeWindowNonRude::Detach()
    {
        if (!m_attached)
        {
            return S_OK;
        }

        if (IsWindow(m_hWnd))
        {
            RemovePropW(m_hWnd, L"NonRudeHWND");

            const DWORD error = GetLastError();
            if (error != ERROR_NOT_FOUND && error != ERROR_SUCCESS)
            {
                RETURN_WIN32_MSG(error, "Failed to remove NonRudeHWND property.");
            }
        }

        m_attached = false;
        return S_OK;
    }
}
