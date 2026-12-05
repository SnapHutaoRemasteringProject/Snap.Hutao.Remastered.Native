#include "pch.h"
#include "StringUtils.h"

#include <malloc.h>

LPSTR WideCharToAnsi(LPCWSTR wideStr)
{
    if (!wideStr)
    {
        return nullptr;
    }

    const int bufferSize = WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, nullptr, 0, nullptr, nullptr);
    if (bufferSize == 0)
    {
        return nullptr;
    }

    auto* ansiStr = static_cast<LPSTR>(malloc(bufferSize));
    if (!ansiStr)
    {
        return nullptr;
    }

    if (WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, ansiStr, bufferSize, nullptr, nullptr) == 0)
    {
        free(ansiStr);
        return nullptr;
    }

    return ansiStr;
}

BOOL IsStringNumeric(LPCWSTR str)
{
    if (!str || str[0] == L'\0')
    {
        return FALSE;
    }

    for (int i = 0; str[i] != L'\0'; i++)
    {
        if (str[i] < L'0' || str[i] > L'9')
        {
            return FALSE;
        }
    }

    return TRUE;
}

DWORD StringToOrdinal(LPCWSTR str)
{
    if (!str)
    {
        return 0;
    }

    DWORD ordinal = 0;
    for (int i = 0; str[i] != L'\0'; i++)
    {
        if (str[i] < L'0' || str[i] > L'9')
        {
            return 0;
        }

        ordinal = ordinal * 10 + (str[i] - L'0');
        if (ordinal > 0xFFFF)
        {
            return 0;
        }
    }

    return ordinal;
}

LPCSTR GetAnsiFunctionName(LPCWSTR wideFunctionName)
{
    if (!wideFunctionName)
    {
        return nullptr;
    }

    if (IsStringNumeric(wideFunctionName))
    {
        const DWORD ordinal = StringToOrdinal(wideFunctionName);
        if (ordinal > 0)
        {
            return reinterpret_cast<LPCSTR>(static_cast<DWORD_PTR>(ordinal));
        }
    }

    return WideCharToAnsi(wideFunctionName);
}

void FreeConvertedString(LPVOID str)
{
    free(str);
}
