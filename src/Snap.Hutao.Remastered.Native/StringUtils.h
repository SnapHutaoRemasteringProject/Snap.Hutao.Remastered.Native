#pragma once

#include "dllmain.h"
#include <Windows.h>

LPSTR WideCharToAnsi(LPCWSTR wideStr);
BOOL IsStringNumeric(LPCWSTR str);
DWORD StringToOrdinal(LPCWSTR str);
LPCSTR GetAnsiFunctionName(LPCWSTR wideFunctionName);
void FreeConvertedString(LPVOID str);
