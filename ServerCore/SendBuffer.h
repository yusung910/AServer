#pragma once

class SendBufferChunk;
// TLS 영역에서 사용될 클래스 객체들이기 때문에
// 단일 스레드에서 사용되는 것으로 가정해도 괜찮음.
//--------------------------------------------
// Send Buffer
//--------------------------------------------

class SendBuffer
{
public:
    SendBuffer(SendBufferChunkRef pOwner, BYTE* pBuffer, uint32 iAllocSize);
    ~SendBuffer();

    BYTE* Buffer() { return m_pBuffer; }
    uint32 AllocSize() { return m_iAllocSize; }
    uint32 WriteSize() { return m_iWriteSize; }
    
    void Close(uint32 iWriteSize);
private:
    BYTE* m_pBuffer;
    uint32 m_iAllocSize = 0;
    //버퍼를 사용하는 크기
    uint32 m_iWriteSize = 0;

    SendBufferChunkRef m_pOwner;
    
};


//--------------------------------------------
// Send Buffer Chunk
//--------------------------------------------
class SendBufferChunk : public std::enable_shared_from_this<SendBufferChunk>
{
    enum
    {
        SEND_BUFFER_CHUNK_SIZE = 6000
    };

public:
    SendBufferChunk();
    ~SendBufferChunk();

    void Reset();
    SendBufferRef Open(uint32 iAllocSize);
    void Close(uint32 iWriteSize);

    bool IsOpen() { return m_bOpen; }
    BYTE* Buffer() { return &m_arrBuffer[m_iUsedSize]; }
    uint32 FreeSize() { return static_cast<uint32>(m_arrBuffer.size() - m_iUsedSize); }

private:
    Array<BYTE, SEND_BUFFER_CHUNK_SIZE> m_arrBuffer = {};
    bool m_bOpen = false;
    uint32 m_iUsedSize = 0;


};


//--------------------------------------------
// Send Buffer Manager
//--------------------------------------------
class SendBufferManager
{
public:
    SendBufferRef Open(uint32 iSize);

private:
    SendBufferChunkRef Pop();
    void Push(SendBufferChunkRef pBuffer);

    static void PushGlobal(SendBufferChunk* pBuffer);

private:
    USE_LOCK;
    Vector<SendBufferChunkRef> m_vSendBufferChunk;

};