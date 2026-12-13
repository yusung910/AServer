#pragma once

/*-----------------
        ProcessMonitor
        - 프로세스 CPU / 메모리 사용량 측정 (직전 Sample 이후 구간 기준)
------------------*/
struct ProcessUsage
{
    double  dProcessCpu = 0.0;              // 이 프로세스 CPU 사용률 (%, 전체 코어 기준 0~100)
    double  dSystemCpu = 0.0;               // 시스템 전체 CPU 사용률 (%)
    uint64  i64WorkingSet = 0;              // 물리 메모리 사용량 (bytes)
    uint64  i64PrivateBytes = 0;    // 전용 커밋 메모리 (bytes) - 누수 감시용
    uint32  iHandleCount = 0;               // 핸들 수 - 소켓/핸들 누수 감시용
};

class ProcessMonitor
{
public:
    ProcessMonitor();
    ProcessUsage Sample();

private:
    static uint64 ToUInt64(const FILETIME& ft);

    int32   m_iCoreCount = 1;
    uint64  m_i64LastWallTime = 0;
    uint64  m_i64LastProcTime = 0;
    uint64  m_i64LastSysIdle = 0;
    uint64  m_i64LastSysTotal = 0;
};