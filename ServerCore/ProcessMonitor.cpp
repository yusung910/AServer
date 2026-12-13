#include "pch.h"
#include "ProcessMonitor.h"
#include <psapi.h>
#pragma comment(lib, "psapi.lib")

ProcessMonitor::ProcessMonitor()
{
    SYSTEM_INFO cInfo;
    ::GetSystemInfo(&cInfo);
    m_iCoreCount = static_cast<int32>(cInfo.dwNumberOfProcessors);

    Sample(); // 기준점 기록 (첫 구간 계산용)
}

uint64 ProcessMonitor::ToUInt64(const FILETIME& ft)
{
    return (static_cast<uint64>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
}

ProcessUsage ProcessMonitor::Sample()
{
    ProcessUsage cUsage;

    // 1. 프로세스 CPU = 구간 CPU 시간 증가량 / (구간 경과 시간 × 코어 수)
    FILETIME ftNow, ftCreate, ftExit, ftKernel, ftUser;
    ::GetSystemTimeAsFileTime(&ftNow);
    ::GetProcessTimes(::GetCurrentProcess(), &ftCreate, &ftExit, &ftKernel, &ftUser);

    const uint64 i64Now = ToUInt64(ftNow);
    const uint64 i64Proc = ToUInt64(ftKernel) + ToUInt64(ftUser);
    if (m_i64LastWallTime != 0 && i64Now > m_i64LastWallTime)
    {
        const double dWall = static_cast<double>(i64Now - m_i64LastWallTime) * m_iCoreCount;
        cUsage.dProcessCpu = static_cast<double>(i64Proc - m_i64LastProcTime) * 100.0 / dWall;
    }
    m_i64LastWallTime = i64Now;
    m_i64LastProcTime = i64Proc;

    // 2. 시스템 CPU (GetSystemTimes의 커널 시간에는 idle 시간이 포함되어 있음)
    FILETIME ftIdle, ftSysKernel, ftSysUser;
    ::GetSystemTimes(&ftIdle, &ftSysKernel, &ftSysUser);

    const uint64 i64Idle = ToUInt64(ftIdle);
    const uint64 i64Total = ToUInt64(ftSysKernel) + ToUInt64(ftSysUser);
    if (m_i64LastSysTotal != 0 && i64Total > m_i64LastSysTotal)
    {
        const uint64 i64TotalDelta = i64Total - m_i64LastSysTotal;
        const uint64 i64IdleDelta = i64Idle - m_i64LastSysIdle;
        cUsage.dSystemCpu = static_cast<double>(i64TotalDelta - i64IdleDelta) * 100.0 / i64TotalDelta;
    }
    m_i64LastSysIdle = i64Idle;
    m_i64LastSysTotal = i64Total;

    // 3. 메모리
    PROCESS_MEMORY_COUNTERS_EX cMem = {};
    if (::GetProcessMemoryInfo(::GetCurrentProcess(),
        reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&cMem), sizeof(cMem)))
    {
        cUsage.i64WorkingSet = cMem.WorkingSetSize;
        cUsage.i64PrivateBytes = cMem.PrivateUsage;
    }

    // 4. 핸들 수
    DWORD dwHandleCount = 0;
    ::GetProcessHandleCount(::GetCurrentProcess(), &dwHandleCount);
    cUsage.iHandleCount = dwHandleCount;

    return cUsage;
}
