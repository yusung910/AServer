#pragma once

#define OUT

#define NAMESPACE_BEGIN(name) namespace name{
#define NAMESPACE_END         }

//-----------------------------------------------------------
// Lock
//-----------------------------------------------------------

#define USE_MANY_LOCKS(count)   Lock m_arrLocks[count];
#define USE_LOCK                USE_MANY_LOCKS(1)
#define READ_LOCK_IDX(idx)      ReadLockGuard cReadLockGuard_##idx(m_arrLocks[idx], typeid(this).name());
#define READ_LOCK               READ_LOCK_IDX(0)
#define WRITE_LOCK_IDX(idx)     WriteLockGuard cWriteLockGuard_##idx(m_arrLocks[idx], typeid(this).name());
#define WRITE_LOCK              WRITE_LOCK_IDX(0)

//-----------------------------------------------------------

////-----------------------------------------------------------
//// Memory
////-----------------------------------------------------------
//#ifdef _DEBUG
//#define x_alloc(size)         PullAllocator::Alloc(size)
//#define x_release(ptr)        PullAllocator::Release(ptr)
//#else
//#define x_alloc(size)         BaseAllocator::Alloc(size)
//#define x_release(ptr)        BaseAllocator::Release(ptr)
//#endif // _DEBUG


//-----------------------------------------------------------


//-----------------------------------------------------------
// Crash
//-----------------------------------------------------------
#define CRASH(cause)                                \
{                                                   \
    uint32* pCrash = nullptr;                        \
    __analysis_assume(pCrash != nullptr);            \
    *pCrash = 0xDEADBEEF;                            \
}

//expr 값이 false면 강제로 Crash 발생
#define ASSERT_CRASH(expr)                          \
{                                                   \
    if(!(expr))                                     \
    {                                               \
        CRASH("ASSERT_CRASH");                      \
        __analysis_assume(expr);                    \
    }                                               \
}
//-----------------------------------------------------------