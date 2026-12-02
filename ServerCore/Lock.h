#pragma once
#include "Types.h"

//-------------------------------
// Reader Writer SpinLock
//-------------------------------

//---------------------------------
// LockFlag(16bit)
// [WWWWWWWW][WWWWWWWW][RRRRRRRRR][RRRRRRRRR]
// W : WriteFlag (Exclusive Lock Owner ThreadID)
// R : ReadFlag (Shared Lock Count)
//---------------------------------

//Write -> Read (가능)
//Read -> Write(불가)
class Lock
{
    enum : uint32
    {
        ACQUIRE_TIMEOUT_TICK = 10000,
        MAX_SPIN_COUNT = 5000,
        WRITE_THREAD_MASK = 0xFFFF'0000,
        READ_COUNT_MASK = 0x0000'FFFF,
        EMPTY_FLAG = 0x0000'0000
    };

public:
    void WriteLock(const char* szName);
    void WriteUnlock(const char* szName);

    void ReadLock(const char* szName);
    void ReadUnlock(const char* szName);

private:
    Atomic<uint32> m_iLockFlag = EMPTY_FLAG;
    uint16 m_iWriteCount = 0;

};

//----------------------------------
// LockGuards
//----------------------------------

class ReadLockGuard
{
public:
    ReadLockGuard(Lock& cTargetLock, const char* szName) : m_cLock(cTargetLock), m_szName(szName){ m_cLock.ReadLock(szName); }
    ~ReadLockGuard() { m_cLock.ReadUnlock(m_szName); }
private:
    Lock& m_cLock;
    const char* m_szName;
};


class WriteLockGuard
{
public:
    WriteLockGuard(Lock& cTargetLock, const char* szName) : m_cLock(cTargetLock), m_szName(szName) { m_cLock.WriteLock(szName); }
    ~WriteLockGuard() { m_cLock.WriteUnlock(m_szName); }
private:
    Lock& m_cLock;
    const char* m_szName;
};