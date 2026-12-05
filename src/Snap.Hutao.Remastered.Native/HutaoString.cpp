#include "pch.h"
#include "HutaoString.h"

namespace hutao
{
    HutaoString::HutaoString(std::wstring value)
        : m_value(std::move(value))
    {
    }

    HRESULT __stdcall HutaoString::GetBuffer(LPCWSTR* buffer)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, buffer, "The argument 'buffer' must not be null.");
        *buffer = m_value.c_str();
        return S_OK;
    }

    wil::com_ptr<IHutaoString> HutaoString::Make(std::wstring_view value)
    {
        return Microsoft::WRL::Make<HutaoString>(std::wstring(value));
    }

    wil::com_ptr<IHutaoString> HutaoString::MakeEmpty()
    {
        return Microsoft::WRL::Make<HutaoString>();
    }

    wil::com_ptr<IHutaoString> HutaoString::MakeFromLocalAlloc(wil::unique_hlocal_string value)
    {
        return Microsoft::WRL::Make<HutaoString>(value ? std::wstring(value.get()) : std::wstring());
    }

    wil::com_ptr<IHutaoString> HutaoString::MakeFromCoTaskMem(wil::unique_cotaskmem_string value)
    {
        return Microsoft::WRL::Make<HutaoString>(value ? std::wstring(value.get()) : std::wstring());
    }
}
