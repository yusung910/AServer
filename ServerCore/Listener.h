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
    bool StartAccept(ServerServiceRef pService);
    void CloseSocket();
    void Release();

public:
    //인터페이스 구현
    virtual HANDLE GetHandle() override;
    virtual void Dispatch(class IOCPEvent* pIocpEvent, int32 iNumOfBytes = 0) override;

private:
    // 수신관련 함수들
    
    // 비동기를 걸어주는 함수
    void RegisterAccept(AcceptEvent* pAcceptEvent);

    void ProcessAccept(AcceptEvent* pAcceptEvent);

protected:
    SOCKET m_hSocket = INVALID_SOCKET;
    Vector<AcceptEvent*> m_vAcceptEvents;
    ServerServiceRef m_pService;
    Atomic<bool> m_bIsClosed = false;
};

