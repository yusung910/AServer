#include "pch.h"
#include "Lock.h"
#include "CoreTLS.h"
#include "DeadLockProfiler.h"
void Lock::WriteLock(const char* szName)
{
#ifdef _DEBUG
    if (g_pDeadLockProfiler) g_pDeadLockProfiler->PushLock(szName);
#endif // _DEBUG

    //동일한 쓰레드가 소유하고 있다면 무조건 성공
    const uint32 iLockThreadID = (m_iLockFlag.load() & WRITE_THREAD_MASK) >> 16;

    if (iLockThreadID == l_iThreadID)
    {
        m_iWriteCount++;
        return;
    }

    //tick체크
    const int64 iBeginTick = ::GetTickCount64();

    //아무도 소유 및 공유하고 있지 않을 때, 경합해서 소유권을 얻는다.
    const uint32 iDesired = ((l_iThreadID << 16) & WRITE_THREAD_MASK);

    while (true)
    {
        for (uint32 iSpinCount = 0; iSpinCount < MAX_SPIN_COUNT; iSpinCount++)
        {
            uint32 iExpected = EMPTY_FLAG;
            if (m_iLockFlag.compare_exchange_strong(OUT iExpected, iDesired))
            {
                m_iWriteCount++;
                return;
            }
        }

        if (::GetTickCount64() - iBeginTick >= ACQUIRE_TIMEOUT_TICK)
            CRASH("LOCK_TIMEOUT!!");

        std::this_thread::yield();
    }
}

void Lock::WriteUnlock(const char* szName)
{
#ifdef _DEBUG
    if (g_pDeadLockProfiler) g_pDeadLockProfiler->PopLock(szName);
#endif // _DEBUG

    //ReadLock 다 풀기 전에는 WriteUnlock 불가
    if ((m_iLockFlag.load() & READ_COUNT_MASK) != 0)
        CRASH("INVALID_UNLOCK_ORDER");


    const int32 iLockCount = --m_iWriteCount;
    if (iLockCount == 0)
        m_iLockFlag.store(EMPTY_FLAG);
}

void Lock::ReadLock(const char* szName)
{
#ifdef _DEBUG
    if (g_pDeadLockProfiler) g_pDeadLockProfiler->PushLock(szName);
#endif // _DEBUG

    // 동일한 쓰레드가 소유하고 있을 경우 무조건 성공
    const uint32 iLockThreadID = (m_iLockFlag.load() & WRITE_THREAD_MASK) >> 16;

    if (iLockThreadID == l_iThreadID)
    {
        m_iLockFlag.fetch_add(1);
        return;
    }

    // 아무도 소유하고 있지 않을 경우 경합해서 공유 카운트를 올린다.
        //tick체크
    const int64 iBeginTick = ::GetTickCount64();
    while (true)
    {
        for (uint32 iSpinCount = 0; iSpinCount < MAX_SPIN_COUNT; iSpinCount++)
        {
            //Write Flag가 0인지 확인
            uint32 iExpected = (m_iLockFlag.load() & READ_COUNT_MASK);

            if (m_iLockFlag.compare_exchange_strong(OUT iExpected, iExpected + 1))
                return;
        }


        if (::GetTickCount64() - iBeginTick >= ACQUIRE_TIMEOUT_TICK)
            CRASH("LOCK_TIMEOUT!!");

        std::this_thread::yield();
    }

}

void Lock::ReadUnlock(const char* szName)
{
#ifdef _DEBUG
    if (g_pDeadLockProfiler) g_pDeadLockProfiler->PopLock(szName);
#endif // _DEBUG
    if ((m_iLockFlag.fetch_sub(1) & READ_COUNT_MASK) == 0)
        CRASH("MULTIPLE_UNLOCK");
}
