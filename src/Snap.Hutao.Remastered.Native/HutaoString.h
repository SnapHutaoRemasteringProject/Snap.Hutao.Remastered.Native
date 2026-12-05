#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoString : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoString>
    {
    public:
        HutaoString() = default;
        explicit HutaoString(std::wstring value);

        HRESULT __stdcall GetBuffer(LPCWSTR* buffer) override;

        static wil::com_ptr<IHutaoString> Make(std::wstring_view value);
        static wil::com_ptr<IHutaoString> MakeEmpty();

        // Creates an IHutaoString from a string that was allocated with LocalAlloc.
        static wil::com_ptr<IHutaoString> MakeFromLocalAlloc(wil::unique_hlocal_string value);

        // Creates an IHutaoString from a string that was allocated with CoTaskMemAlloc.
        static wil::com_ptr<IHutaoString> MakeFromCoTaskMem(wil::unique_cotaskmem_string value);

    private:
        const std::wstring m_value;
    };
}
