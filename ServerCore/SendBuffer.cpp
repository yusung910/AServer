#include "pch.h"
#include "SendBuffer.h"
//--------------------------------------------
// Send Buffer
//--------------------------------------------
SendBuffer::SendBuffer(SendBufferChunkRef owner, BYTE* buffer, uint32 allocSize)
    :_owner(owner), _buffer(buffer), _allocSize(allocSize)
{
    
}

SendBuffer::~SendBuffer()
{
}

void SendBuffer::Close(uint32 writeSize)
{
    ASSERT_CRASH(_allocSize >= writeSize);
    _writeSize = writeSize;
    _owner->Close(writeSize);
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
    _open = false;
    _usedSize = 0;
}
SendBufferRef SendBufferChunk::Open(uint32 allocSize)
{
    ASSERT_CRASH(allocSize <= SEND_BUFFER_CHUNK_SIZE);
    ASSERT_CRASH(_open == false);

    if (allocSize > FreeSize())
        return nullptr;

    _open = true;
    
    return ObjectPool<SendBuffer>::MakeShared(shared_from_this(), Buffer(), allocSize);
}

void SendBufferChunk::Close(uint32 writeSize)
{
    ASSERT_CRASH(_open == true);
    _open = false;
    _usedSize += writeSize;
}


//--------------------------------------------
// Send Buffer Manager
//--------------------------------------------
// 
//Buffer Pool의 일부분을 사용할만큼 반환한다.
SendBufferRef SendBufferManager::Open(uint32 size)
{
    if (LSendBufferChunk == nullptr)
    {
        LSendBufferChunk = Pop();
        LSendBufferChunk->Reset();
    }

    ASSERT_CRASH(LSendBufferChunk->IsOpen() == false);

    // 사용 완료 되었을 경우 교체
    if (LSendBufferChunk->FreeSize() < size)
    {
        LSendBufferChunk = Pop();
        LSendBufferChunk->Reset();
    }

    std::cout << "FREE : " << LSendBufferChunk->FreeSize() << std::endl;
    return LSendBufferChunk->Open(size);
}

SendBufferChunkRef SendBufferManager::Pop()
{
    std::cout << "PushGlobal SendBuffer Pop" << std::endl;
    {
        WRITE_LOCK;
        if (_sendBufferChunk.empty() == false)
        {
            SendBufferChunkRef sendBufferChunk = _sendBufferChunk.back();
            _sendBufferChunk.pop_back();
            return sendBufferChunk;
        }
    }
    return SendBufferChunkRef(xnew<SendBufferChunk>(), PushGlobal);
}

//사용한 버퍼를 반환
void SendBufferManager::Push(SendBufferChunkRef buffer)
{
    WRITE_LOCK;
    _sendBufferChunk.push_back(buffer);
}

void SendBufferManager::PushGlobal(SendBufferChunk* buffer)
{
    std::cout << "PushGlobal SendBufferChunk" << std::endl;
    GSendBufferManager->Push(SendBufferChunkRef(buffer, PushGlobal));
}