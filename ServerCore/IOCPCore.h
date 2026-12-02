#pragma once
//---------------------------------------------
// IOCP Object
//---------------------------------------------
class IOCPObject : public std::enable_shared_from_this<IOCPObject>
{

public:
    virtual HANDLE GetHandle() abstract;
    virtual void Dispatch(class IOCPEvent* pIocpEvent, int32 iNumOfBytes = 0) abstract;
};

//---------------------------------------------
// IOCP Core
//---------------------------------------------

class IOCPCore
{
public:
    IOCPCore();
    ~IOCPCore();

    HANDLE GetHandle() { return m_hIocpHandle; }

    //소켓 등록
    bool Register(IOCPObjectRef pIocpObject);

    //IOCP 탐색
    bool Dispatch(uint32 iTimoutMS = INFINITE);

private:
    HANDLE m_hIocpHandle;
};