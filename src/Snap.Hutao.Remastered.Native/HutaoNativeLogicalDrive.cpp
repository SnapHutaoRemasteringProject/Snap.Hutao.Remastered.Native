#include "pch.h"
#include "HutaoNativeLogicalDrive.h"

namespace hutao
{
    HRESULT HutaoNativeLogicalDrive::QueryDiskFreeSpace(PCWSTR path, ULARGE_INTEGER* size)
    {
        RETURN_HR_IF_MSG(E_INVALIDARG, path == nullptr || path[0] == L'\0',
            "The argument 'path' must not be null or empty.");

        const size_t length = wcslen(path);
        RETURN_HR_IF_MSG(E_INVALIDARG, length == 0 || path[length - 1] != L'\\',
            "The path must end with a '\\'.");

        RETURN_HR_IF_NULL_MSG(E_POINTER, size, "The argument 'size' must not be null.");

        ULARGE_INTEGER freeBytesAvailableToCaller{};
        if (!::GetDiskFreeSpaceExW(path, &freeBytesAvailableToCaller, nullptr, nullptr))
        {
            RETURN_LAST_ERROR_MSG("Failed to get disk free space.");
        }

        *size = freeBytesAvailableToCaller;
        return S_OK;
    }

    HRESULT __stdcall HutaoNativeLogicalDrive::GetDiskFreeSpace(PCWSTR path, long long* bytes)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, bytes, "The argument 'bytes' must not be null.");

        ULARGE_INTEGER size{};
        RETURN_IF_FAILED(QueryDiskFreeSpace(path, &size));

        *bytes = static_cast<long long>(size.QuadPart);
        return S_OK;
    }
}


