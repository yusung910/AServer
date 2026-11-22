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
    RecvBuffer(int32 bufferSize);
    ~RecvBuffer();

    void Clean();
    bool OnRead(int32 numOfBytes);
    bool OnWrite(int32 numOfBytes);

    BYTE* ReadPos() { return &_buffer[_readPos]; }
    BYTE* WritePos() { return &_buffer[_writePos]; }

    //유효한 데이터 크기(write위치 - read 위치)
    int32 DataSize() { return _writePos - _readPos; }
    int32 FreeSize() { return _capacity - _writePos; }

private:
    int32 _capacity = 0;
    int32 _bufferSize = 0;

    //Cursor(커서) 위치라고 생각
    int32 _readPos = 0;
    int32 _writePos = 0;

    Vector<BYTE> _buffer;
};

