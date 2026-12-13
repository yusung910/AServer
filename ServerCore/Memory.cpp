#include "pch.h"
#include "Memory.h"
#include "MemoryPool.h"

MemoryManager::MemoryManager()
{
    int32 iSize = 0;
    int32 iTableIdx = 0;
    for (iSize = 32; iSize <= 1024; iSize += 32)
    {
        MemoryPool* pPool = new MemoryPool(iSize);
        m_vPools.push_back(pPool);
        while (iTableIdx <= iSize)
        {
            m_arrPoolTable[iTableIdx] = pPool;
            iTableIdx++;
        }
    }

    for (iSize = 1024 + 128; iSize <= 2048; iSize += 128)
    {
        MemoryPool* pPool = new MemoryPool(iSize);
        m_vPools.push_back(pPool);
        while (iTableIdx <= iSize)
        {
            m_arrPoolTable[iTableIdx] = pPool;
            iTableIdx++;
        }
    }

    for (iSize = 2048 + 256; iSize <= 4096; iSize += 256)
    {
        MemoryPool* pPool = new MemoryPool(iSize);
        m_vPools.push_back(pPool);
        while (iTableIdx <= iSize)
        {
            m_arrPoolTable[iTableIdx] = pPool;
            iTableIdx++;
        }
    }

    ASSERT_CRASH(iTableIdx == MAX_ALLOC_SIZE + 1);
}

MemoryManager::~MemoryManager()
{
    for (MemoryPool* pPool : m_vPools)
    {
        delete pPool;
    }

    m_vPools.clear();
}

void* MemoryManager::Allocate(int32 iSize)
{
    // ① 음수 크기와 +헤더 크기 오버플로 차단 → 인덱스는 항상 1 이상
    ASSERT_CRASH(iSize >= 0 && iSize <= INT32_MAX - static_cast<int32>(sizeof(MemoryHeader)));

    MemoryHeader* pcHeader = nullptr;
    const int32 iAllocSize = iSize + static_cast<int32>(sizeof(MemoryHeader));

#ifdef _STOMP
    pcHeader = reinterpret_cast<MemoryHeader*>(StompAllocator::Alloc(iAllocSize));
#else
    if (iAllocSize > MAX_ALLOC_SIZE)
    {
        // 메모리 풀링 최대 크기 벗어나면 일반 크기로 할당
        pcHeader = reinterpret_cast<MemoryHeader*>(::_aligned_malloc(iAllocSize, SLIST_ALIGNMENT));
    }
    else
    {
        pcHeader = m_arrPoolTable[iAllocSize]->Pop();
    }
#endif
    ASSERT_CRASH(pcHeader != nullptr);

    return MemoryHeader::AttachHeader(pcHeader, iAllocSize);
}

void MemoryManager::Release(void* pPtr)
{
    MemoryHeader* pcHeader = MemoryHeader::DetachHeader(pPtr);
    const int32 iAllocSize = pcHeader->m_iAllocSize;

    ASSERT_CRASH(iAllocSize > 0);

#ifdef _STOMP
    StompAllocator::Release(pcHeader);
#else
    if (iAllocSize > MAX_ALLOC_SIZE)
    {
        _aligned_free(pcHeader);
    }
    else
    {
        m_arrPoolTable[iAllocSize]->Push(pcHeader);
    }
#endif

}
