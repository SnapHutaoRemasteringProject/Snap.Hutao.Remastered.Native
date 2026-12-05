#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativeLogicalDrive : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativeLogicalDrive>
    {
    public:
        HRESULT __stdcall GetDiskFreeSpace(PCWSTR path, long long* bytes) override;

    private:
        static HRESULT QueryDiskFreeSpace(PCWSTR path, ULARGE_INTEGER* size);
    };
}


