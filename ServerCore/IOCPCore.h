#pragma once
//---------------------------------------------
// IOCP Object
//---------------------------------------------
class IOCPObject : public std::enable_shared_from_this<IOCPObject>
{

public:
    virtual HANDLE GetHandle() abstract;
    virtual void Dispatch(class IOCPEvent* iocpEvent, int32 numOfBytes = 0) abstract;
};

//---------------------------------------------
// IOCP Core
//---------------------------------------------

class IOCPCore
{
public:
    IOCPCore();
    ~IOCPCore();

    HANDLE GetHandle() { return _iocpHandle; }

    //소켓 등록
    bool Register(IOCPObjectRef iocpObject);

    //IOCP 탐색
    bool Dispatch(uint32 timoutMS = INFINITE);

private:
    HANDLE _iocpHandle;
};