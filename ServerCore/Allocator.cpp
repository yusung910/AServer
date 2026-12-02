#include "pch.h"
#include "Allocator.h"
#include "Memory.h"
//--------------------------------
// Base Allocater
//--------------------------------

void* BaseAllocator::Alloc(int32 iSize)
{
    return ::malloc(iSize);
}

void BaseAllocator::Release(void* pPtr)
{
    ::free(pPtr);
}


//--------------------------------
// Stomp Allocator
//--------------------------------
void* StompAllocator::Alloc(int32 iSize)
{
    const int64 iPageCount = (iSize + PAGE_SIZE - 1) / PAGE_SIZE;
    const int64 iDataOffset = iPageCount * PAGE_SIZE - iSize;
    void* pBaseAddress = ::VirtualAlloc(NULL, iPageCount * PAGE_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

    return static_cast<void*>(static_cast<int8*>(pBaseAddress) + iDataOffset);
}

void StompAllocator::Release(void* pPtr)
{
    const int64 iAddress = reinterpret_cast<int64>(pPtr);
    const int64 iBaseAddress = iAddress - (iAddress % PAGE_SIZE);
    ::VirtualFree(reinterpret_cast<void*>(iBaseAddress), 0, MEM_RELEASE);
}


//--------------------------------
// Pull Allocator
//--------------------------------
void* PullAllocator::Alloc(int32 iSize)
{
    return g_pMemoryManager->Allocate(iSize);
}

void PullAllocator::Release(void* pPtr)
{
    g_pMemoryManager->Release(pPtr);
}
