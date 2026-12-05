#include "pch.h"
#include "ProcessUtils.h"
#include <TlHelp32.h>
#include <wchar.h>
#include <string.h>

// 获取进程的主线程ID（创建时间最早的线程）
DWORD GetMainThreadId(DWORD processId)
{
    DWORD mainThreadId = 0;
    ULONGLONG minCreateTime = ~(ULONGLONG)0; // 最大可能值

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    THREADENTRY32 te32;
    te32.dwSize = sizeof(THREADENTRY32);

    if (Thread32First(hSnapshot, &te32)) {
        do {
            if (te32.th32OwnerProcessID == processId) {
                // 打开线程句柄以获取创建时间
                HANDLE hThread = OpenThread(
                    THREAD_QUERY_INFORMATION,
                    FALSE,
                    te32.th32ThreadID);

                if (hThread) {
                    FILETIME createTime, exitTime, kernelTime, userTime;
                    if (GetThreadTimes(hThread, &createTime, &exitTime,
                        &kernelTime, &userTime)) {
                        ULONGLONG createTime64 = ((ULONGLONG)createTime.dwHighDateTime << 32) |
                            createTime.dwLowDateTime;

                        // 找到创建时间最早的线程（通常是主线程）
                        if (createTime64 < minCreateTime) {
                            minCreateTime = createTime64;
                            mainThreadId = te32.th32ThreadID;
                        }
                    }
                    CloseHandle(hThread);
                }
            }
        } while (Thread32Next(hSnapshot, &te32));
    }

    CloseHandle(hSnapshot);
    return mainThreadId;
}

// 查找进程的任意线程ID
DWORD FindAnyThreadId(DWORD processId)
{
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    THREADENTRY32 te32;
    te32.dwSize = sizeof(THREADENTRY32);

    if (Thread32First(hSnapshot, &te32)) {
        do {
            if (te32.th32OwnerProcessID == processId) {
                DWORD threadId = te32.th32ThreadID;
                CloseHandle(hSnapshot);
                return threadId;
            }
        } while (Thread32Next(hSnapshot, &te32));
    }

    CloseHandle(hSnapshot);
    return 0;
}

