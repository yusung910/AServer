#pragma once
#include "IOCPCore.h"
#include "NetworkAddress.h"
class AcceptEvent;
class ServerService;

//--------------------------------------------
// Listener
//--------------------------------------------
class Listener : public IOCPObject
{
public:
    Listener() = default;
    ~Listener();

public:
    //외부에서 호출
    bool StartAccept(ServerServiceRef service);
    void CloseSocket();

public:
    //인터페이스 구현
    virtual HANDLE GetHandle() override;
    virtual void Dispatch(class IOCPEvent* iocpEvent, int32 numOfBytes = 0) override;

private:
    // 수신관련 함수들
    
    // 비동기를 걸어주는 함수
    void RegisterAccept(AcceptEvent* acceptEvent);

    void ProcessAccept(AcceptEvent* acceptEvent);

protected:
    SOCKET _socket = INVALID_SOCKET;
    Vector<AcceptEvent*> _acceptEvents;
    ServerServiceRef _service;
};

