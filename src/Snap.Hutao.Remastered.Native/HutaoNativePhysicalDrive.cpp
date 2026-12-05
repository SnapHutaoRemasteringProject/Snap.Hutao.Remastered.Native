#include "pch.h"
#include "HutaoNativePhysicalDrive.h"

#include <winioctl.h>

namespace hutao
{
    namespace
    {
        wil::unique_hfile OpenDevice(PCWSTR path)
        {
            wil::unique_hfile file{ CreateFileW(
                path,
                GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                nullptr,
                OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL,
                nullptr) };
            return file;
        }
    }

    HRESULT HutaoNativePhysicalDrive::GetDiskNumber(HANDLE device, DWORD* diskNumber)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, diskNumber, "The argument 'diskNumber' must not be null.");

        STORAGE_DEVICE_NUMBER number{};
        DWORD bytesReturned = 0;
        if (DeviceIoControl(device, IOCTL_STORAGE_GET_DEVICE_NUMBER, nullptr, 0, &number, sizeof(number), &bytesReturned, nullptr))
        {
            *diskNumber = number.DeviceNumber;
            return S_OK;
        }

        DWORD error = GetLastError();
        if (error != ERROR_INVALID_FUNCTION)
        {
            if (error == ERROR_SUCCESS)
            {
                return S_OK;
            }

            RETURN_WIN32_MSG(error, "Failed to get the disk number.");
        }

        // Fall back to the volume disk extents.
        VOLUME_DISK_EXTENTS singleExtent{};
        if (DeviceIoControl(device, IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS, nullptr, 0, &singleExtent, sizeof(singleExtent), &bytesReturned, nullptr))
        {
            *diskNumber = singleExtent.Extents[0].DiskNumber;
            return S_OK;
        }

        error = GetLastError();
        if (error != ERROR_MORE_DATA)
        {
            if (error == ERROR_SUCCESS)
            {
                return S_OK;
            }

            RETURN_WIN32_MSG(error, "Failed to get the disk number.");
        }

        const size_t extentCount = singleExtent.NumberOfDiskExtents;
        const size_t bufferSize = sizeof(VOLUME_DISK_EXTENTS) + (extentCount > 0 ? (extentCount - 1) : 0) * sizeof(DISK_EXTENT);
        std::vector<BYTE> buffer(bufferSize);

        if (!DeviceIoControl(device, IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS, nullptr, 0, buffer.data(), static_cast<DWORD>(buffer.size()), &bytesReturned, nullptr))
        {
            error = GetLastError();
            if (error == ERROR_INVALID_FUNCTION)
            {
                RETURN_HR_MSG(E_UNEXPECTED, "Failed to get the disk number.");
            }

            if (error == ERROR_SUCCESS)
            {
                return S_OK;
            }

            RETURN_WIN32_MSG(error, "Failed to get the disk number.");
        }

        const auto* extents = reinterpret_cast<const VOLUME_DISK_EXTENTS*>(buffer.data());
        *diskNumber = extents->Extents[0].DiskNumber;
        return S_OK;
    }

    HRESULT HutaoNativePhysicalDrive::IsSolidState(HANDLE device, BOOL* isSSD)
    {
        RETURN_HR_IF_NULL_MSG(E_POINTER, isSSD, "The argument 'isSSD' must not be null.");

        STORAGE_PROPERTY_QUERY trimQuery{};
        trimQuery.PropertyId = StorageDeviceTrimProperty;
        trimQuery.QueryType = PropertyStandardQuery;

        // The original first probes the property with no output buffer. If the
        // device does not support it, the drive is simply reported as non-SSD.
        if (!DeviceIoControl(device, IOCTL_STORAGE_QUERY_PROPERTY, &trimQuery, sizeof(trimQuery), nullptr, 0, nullptr, nullptr))
        {
            *isSSD = FALSE;
            return S_OK;
        }

        DEVICE_TRIM_DESCRIPTOR trim{};
        DWORD bytesReturned = 0;
        if (!DeviceIoControl(device, IOCTL_STORAGE_QUERY_PROPERTY, &trimQuery, sizeof(trimQuery), &trim, sizeof(trim), &bytesReturned, nullptr))
        {
            RETURN_LAST_ERROR_MSG("Failed to query TrimEnabled.");
        }

        if (!trim.TrimEnabled)
        {
            *isSSD = FALSE;
            return S_OK;
        }

        STORAGE_PROPERTY_QUERY deviceQuery{};
        deviceQuery.PropertyId = StorageDeviceProperty;
        deviceQuery.QueryType = PropertyStandardQuery;

        STORAGE_DEVICE_DESCRIPTOR deviceDescriptor{};
        if (!DeviceIoControl(device, IOCTL_STORAGE_QUERY_PROPERTY, &deviceQuery, sizeof(deviceQuery), &deviceDescriptor, sizeof(deviceDescriptor), &bytesReturned, nullptr))
        {
            RETURN_LAST_ERROR_MSG("Failed to query the storage bus type.");
        }

        constexpr DWORD solidStateBusTypes = 0x120800;
        if (deviceDescriptor.BusType > 0x14 || (solidStateBusTypes & (1u << deviceDescriptor.BusType)) == 0)
        {
            *isSSD = FALSE;
            return S_OK;
        }

        STORAGE_PROPERTY_QUERY seekPenaltyQuery{};
        seekPenaltyQuery.PropertyId = StorageDeviceSeekPenaltyProperty;
        seekPenaltyQuery.QueryType = PropertyStandardQuery;

        if (!DeviceIoControl(device, IOCTL_STORAGE_QUERY_PROPERTY, &seekPenaltyQuery, sizeof(seekPenaltyQuery), nullptr, 0, nullptr, nullptr))
        {
            *isSSD = FALSE;
            return S_OK;
        }

        DEVICE_SEEK_PENALTY_DESCRIPTOR seekPenalty{};
        if (!DeviceIoControl(device, IOCTL_STORAGE_QUERY_PROPERTY, &seekPenaltyQuery, sizeof(seekPenaltyQuery), &seekPenalty, sizeof(seekPenalty), &bytesReturned, nullptr))
        {
            RETURN_LAST_ERROR_MSG("Failed to query IncursSeekPenalty.");
        }

        *isSSD = seekPenalty.IncursSeekPenalty ? FALSE : TRUE;
        return S_OK;
    }

    HRESULT __stdcall HutaoNativePhysicalDrive::IsPathOnSolidStateDrive(PCWSTR root, BOOL* isSSD)
    {
        RETURN_HR_IF_MSG(E_INVALIDARG, root == nullptr || root[0] == L'\0',
            "The argument 'root' must not be null or empty.");
        RETURN_HR_IF_NULL_MSG(E_POINTER, isSSD, "The argument 'isSSD' must not be null.");

        std::wstring path(root);
        if (!path.empty())
        {
            // The original strips the trailing character unconditionally.
            path.pop_back();
        }

        wil::unique_hfile logical = OpenDevice((L"\\\\.\\" + path).c_str());
        RETURN_LAST_ERROR_IF_MSG(!logical, "Failed to open the logical drive.");

        DWORD diskNumber = 0;
        RETURN_IF_FAILED(GetDiskNumber(logical.get(), &diskNumber));

        const std::wstring physicalPath = L"\\\\.\\PHYSICALDRIVE" + std::to_wstring(diskNumber);
        wil::unique_hfile physical = OpenDevice(physicalPath.c_str());
        RETURN_LAST_ERROR_IF_MSG(!physical, "Failed to open the physical drive.");

        RETURN_IF_FAILED(IsSolidState(physical.get(), isSSD));
        return S_OK;
    }
}
