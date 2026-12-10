#include "pch.h"
#include "SendBuffer.h"
//--------------------------------------------
// Send Buffer
//--------------------------------------------
SendBuffer::SendBuffer(SendBufferChunkRef pOwner, BYTE* pBuffer, uint32 iAllocSize)
    :m_pOwner(pOwner), m_pBuffer(pBuffer), m_iAllocSize(iAllocSize)
{
    
}

SendBuffer::~SendBuffer()
{
}

void SendBuffer::Close(uint32 iWriteSize)
{
    ASSERT_CRASH(m_iAllocSize >= iWriteSize);
    m_iWriteSize = iWriteSize;
    m_pOwner->Close(iWriteSize);
}

//--------------------------------------------
// Send Buffer Chunk
//--------------------------------------------
SendBufferChunk::SendBufferChunk()
{

}
SendBufferChunk::~SendBufferChunk()
{

}

void SendBufferChunk::Reset()
{
    m_bOpen = false;
    m_iUsedSize = 0;
}
SendBufferRef SendBufferChunk::Open(uint32 iAllocSize)
{
    ASSERT_CRASH(iAllocSize <= SEND_BUFFER_CHUNK_SIZE);
    ASSERT_CRASH(m_bOpen == false);

    if (iAllocSize > FreeSize())
        return nullptr;

    m_bOpen = true;
    
    return ObjectPool<SendBuffer>::MakeShared(shared_from_this(), Buffer(), iAllocSize);
}

void SendBufferChunk::Close(uint32 iWriteSize)
{
    ASSERT_CRASH(m_bOpen == true);
    m_bOpen = false;
    m_iUsedSize += iWriteSize;
}


//--------------------------------------------
// Send Buffer Manager
//--------------------------------------------
// 
//Buffer Pool의 일부분을 사용할만큼 반환한다.
SendBufferRef SendBufferManager::Open(uint32 iSize)
{
    if (l_pSendBufferChunk == nullptr)
    {
        l_pSendBufferChunk = Pop();
        l_pSendBufferChunk->Reset();
    }

    ASSERT_CRASH(l_pSendBufferChunk->IsOpen() == false);

    // 사용 완료 되었을 경우 교체
    if (l_pSendBufferChunk->FreeSize() < iSize)
    {
        l_pSendBufferChunk = Pop();
        l_pSendBufferChunk->Reset();
    }

    std::cout << "FREE : " << l_pSendBufferChunk->FreeSize() << std::endl;
    return l_pSendBufferChunk->Open(iSize);
}

SendBufferChunkRef SendBufferManager::Pop()
{
    std::cout << "PushGlobal SendBuffer Pop" << std::endl;
    {
        WRITE_LOCK;
        if (m_vSendBufferChunk.empty() == false)
        {
            SendBufferChunkRef pSendBufferChunk = m_vSendBufferChunk.back();
            m_vSendBufferChunk.pop_back();
            return pSendBufferChunk;
        }
    }
    return SendBufferChunkRef(xnew<SendBufferChunk>(), PushGlobal);
}

//사용한 버퍼를 반환
void SendBufferManager::Push(SendBufferChunkRef pBuffer)
{
    WRITE_LOCK;
    m_vSendBufferChunk.push_back(pBuffer);
}

void SendBufferManager::PushGlobal(SendBufferChunk* pBuffer)
{
    std::cout << "PushGlobal SendBufferChunk" << std::endl;
    if (g_pSendBufferManager == nullptr)
    {
        xdelete(pBuffer);
        return;
    }
    g_pSendBufferManager->Push(SendBufferChunkRef(pBuffer, PushGlobal));
}