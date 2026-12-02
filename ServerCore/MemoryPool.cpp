#include "pch.h"
#include "MemoryPool.h"

//---------------------------------
// MemoryPool
//---------------------------------

MemoryPool::MemoryPool(int32 iAllocSize) : m_iAllocSize(iAllocSize)
{
    ::InitializeSListHead(&m_cHeader);
}

MemoryPool::~MemoryPool()
{
    while (MemoryHeader* pcMemory = static_cast<MemoryHeader*>(::InterlockedPopEntrySList(&m_cHeader)))
        ::_aligned_free(pcMemory);
}

void MemoryPool::Push(MemoryHeader* pcPtr)
{
    pcPtr->m_iAllocSize = 0;
    // Pool에 메모리 반납
    ::InterlockedPushEntrySList(&m_cHeader, static_cast<PSLIST_ENTRY>(pcPtr));

    m_iUseCount.fetch_sub(1);
    m_iReserveCount.fetch_add(1);
}

MemoryHeader* MemoryPool::Pop()
{
    MemoryHeader* pcMemory = static_cast<MemoryHeader*>(::InterlockedPopEntrySList(&m_cHeader));
    

    if (pcMemory == nullptr)
    {
        pcMemory = reinterpret_cast<MemoryHeader*>(::_aligned_malloc(m_iAllocSize, SLIST_ALIGNMENT));
    }
    else
    {
        ASSERT_CRASH(pcMemory->m_iAllocSize == 0);
        m_iReserveCount.fetch_sub(1);
    }

    m_iUseCount.fetch_add(1);

    return pcMemory;
}
