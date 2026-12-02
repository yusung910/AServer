#pragma once
enum
{
    SLIST_ALIGNMENT = 16
};
//---------------------------------
// MemoryHeader
//---------------------------------
DECLSPEC_ALIGN(SLIST_ALIGNMENT)
struct MemoryHeader : public SLIST_ENTRY
{
    // [MemoryHeader][Data]
    MemoryHeader(int32 iSize) : m_iAllocSize(iSize) {}

    static void* AttachHeader(MemoryHeader* pcHeader, int32 iSize)
    {
        new(pcHeader)MemoryHeader(iSize);
        return reinterpret_cast<void*>(++pcHeader);
    }

    static MemoryHeader* DetachHeader(void* pPtr)
    {
        MemoryHeader* pcHeader = reinterpret_cast<MemoryHeader*> (pPtr) - 1;

        return pcHeader;
    }

    int32 m_iAllocSize;


};

//---------------------------------
// MemoryHeader
//---------------------------------
class MemoryPool
{
public:
    MemoryPool(int32 iAllocSize);
    ~MemoryPool();

    void Push(MemoryHeader* pcPtr);
    MemoryHeader* Pop();
private:
    SLIST_HEADER m_cHeader;

    int32 m_iAllocSize = 0;
    std::atomic<int32> m_iUseCount = 0;
    std::atomic<int32> m_iReserveCount = 0;

    USE_LOCK;
    std::queue<MemoryHeader*> m_qQueue;
};

