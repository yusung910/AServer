#pragma once

//-----------------------------------------------
// Receive Buffer Class
//-----------------------------------------------
// buffer 클래스로 메모리 낭비를 줄이기 위해 누적해서 관리
// 
// [r][][][][][w][][][][][][][][][][][]

class RecvBuffer
{
    //버퍼 사이즈를 여유있게 추가로 생성하기 위한 enum
    enum { BUFFER_COUNT = 10 };

public:
    RecvBuffer(int32 iBufferSize);
    ~RecvBuffer();

    void Clean();
    bool OnRead(int32 iNumOfBytes);
    bool OnWrite(int32 iNumOfBytes);

    BYTE* ReadPos() { return &m_vBuffer[m_iReadPos]; }
    BYTE* WritePos() { return &m_vBuffer[m_iWritePos]; }

    //유효한 데이터 크기(write위치 - read 위치)
    int32 DataSize() { return m_iWritePos - m_iReadPos; }
    int32 FreeSize() { return m_iCapacity - m_iWritePos; }

private:
    int32 m_iCapacity = 0;
    int32 m_iBufferSize = 0;

    //Cursor(커서) 위치라고 생각
    int32 m_iReadPos = 0;
    int32 m_iWritePos = 0;

    Vector<BYTE> m_vBuffer;
};

