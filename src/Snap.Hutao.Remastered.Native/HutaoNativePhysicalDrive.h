#pragma once

#include "pch.h"

namespace hutao
{
    class HutaoNativePhysicalDrive : public Microsoft::WRL::RuntimeClass<
        Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
        IAgileObject,
        IHutaoNativePhysicalDrive>
    {
    public:
        HRESULT __stdcall IsPathOnSolidStateDrive(PCWSTR root, BOOL* isSSD) override;

    private:
        static HRESULT GetDiskNumber(HANDLE device, DWORD* diskNumber);
        static HRESULT IsSolidState(HANDLE device, BOOL* isSSD);
    };
}
