#pragma once

#include <Windows.h>
#include <cstdint>
#include <wil/result.h>

namespace hutao
{
    enum class FailureType
    {
        Exception,
        Return,
        Log,
        FailFast,
    };

    enum class FailureFlags
    {
        None = 0x00,
        RequestFailFast = 0x01,
        RequestSuppressTelemetry = 0x02,
        RequestDebugBreak = 0x04,
        NtStatus = 0x08,
    };

    struct CallContextInfo
    {
        long contextId;
        PCSTR contextName;
        PCWSTR contextMessage;
    };

    // Must stay layout-compatible with wil::FailureInfo.
    struct FailureInfo
    {
        FailureType type;
        FailureFlags flags;
        HRESULT hr;
        NTSTATUS status;
        long failureId;
        PCWSTR pszMessage;
        DWORD threadId;
        PCSTR pszCode;
        PCSTR pszFunction;
        PCSTR pszFile;
        unsigned int uLineNumber;
        int cFailureCount;
        PCSTR pszCallContext;
        CallContextInfo callContextOriginating;
        CallContextInfo callContextCurrent;
        PCSTR pszModule;
        void* returnAddress;
        void* callerReturnAddress;
    };

    static_assert(sizeof(FailureInfo) == sizeof(wil::FailureInfo), "FailureInfo must match wil::FailureInfo");
}
