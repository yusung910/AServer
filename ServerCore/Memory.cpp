#include "pch.h"
#include "Memory.h"
#include "MemoryPool.h"

MemoryManager::MemoryManager()
{
    int32 size = 0;
    int32 tableIdx = 0;
    for (size = 32; size <= 1024; size += 32)
    {
        MemoryPool* pool = new MemoryPool(size);
        _pools.push_back(pool);
        while (tableIdx <= size)
        {
            _poolTable[tableIdx] = pool;
            tableIdx++;
        }
    }

    for (; size <= 2048; size += 128)
    {
        MemoryPool* pool = new MemoryPool(size);
        _pools.push_back(pool);
        while (tableIdx <= size)
        {
            _poolTable[tableIdx] = pool;
            tableIdx++;
        }
    }

    for (; size <= 2048; size += 256)
    {
        MemoryPool* pool = new MemoryPool(size);
        _pools.push_back(pool);
        while (tableIdx <= size)
        {
            _poolTable[tableIdx] = pool;
            tableIdx++;
        }
    }
}

MemoryManager::~MemoryManager()
{
    for (MemoryPool* pool : _pools)
    {
        delete pool;
    }

    _pools.clear();
}

void* MemoryManager::Allocate(int32 size)
{
    MemoryHeader* header = nullptr;
    const int32 allocSize = size + sizeof(MemoryHeader);

#ifdef _STOMP
    header = reinterpret_cast<MemoryHeader*>(StompAllocator::Alloc(allocSize));
#else
    if (allocSize > MAX_ALLOC_SIZE)
    {
        // 메모리 풀링 최대 크기 벗어나면 일반 크기로 할당
        header = reinterpret_cast<MemoryHeader*>(::_aligned_malloc(allocSize, SLIST_ALIGNMENT));
    }
    else
    {
        header = _poolTable[allocSize]->Pop();
    }
#endif
    return MemoryHeader::AttachHeader(header, allocSize);
}

void MemoryManager::Release(void* ptr)
{
    MemoryHeader* header = MemoryHeader::DetachHeader(ptr);
    const int32 allocSize = header->allocSize;

    ASSERT_CRASH(allocSize > 0);

#ifdef _STOMP
    StompAllocator::Release(ptr);
#else
    if (allocSize > MAX_ALLOC_SIZE)
    {
        _aligned_free(header);
    }
    else
    {
        _poolTable[allocSize]->Push(header);
    }
#endif

}
