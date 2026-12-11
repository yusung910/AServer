#pragma once

class Session;

enum class EventType : uint8
{
    Connect,
    Disconnect,
    Accept,
    //PreRecv, 제로 바이트 send 관련.
    Recv,
    Send,
    Error,
    Max
};

//---------------------------------------------
// IOCP Event
//---------------------------------------------
// IOCPEvent 클래스는 OVERLAPPED 클래스를 상속 받는다
// 이때 IOCPEvent를 다시 상속 받아 ConnectEvent, AcceptEvent 클래스를 생성하게되는데
// virtual 함수를 사용해서는 안된다
// 이유는 vtable(가상 함수 테이블) 생성으로 인해
// 클래스 포인터 주소 맨 첫자리가 OVERLAPPED를 가리켜야 하는데
// vtable로 인해 다른 주소로 변경될 수 있기 때문
//---------------------------------------------

class IOCPEvent : public OVERLAPPED
{
public:
    IOCPEvent(EventType eType);
    void Init();

public:
    EventType m_eEventType;
    IOCPObjectRef m_pOwner;
    int32 m_iErrorCode = 0;
};


//------------------------------------------
// Connect Event
//------------------------------------------
class ConnectEvent : public IOCPEvent
{
public:
    ConnectEvent() : IOCPEvent(EventType::Connect) {}
};

//------------------------------------------
// Disconnect Event
//------------------------------------------
class DisconnectEvent : public IOCPEvent
{
public:
    DisconnectEvent() : IOCPEvent(EventType::Disconnect) {}
};



//------------------------------------------
// Accept Event
//------------------------------------------
class AcceptEvent : public IOCPEvent
{
public:
    AcceptEvent() : IOCPEvent(EventType::Accept) {}

public:
    // TODO
    //Client Session
    SessionRef m_pSession = nullptr;
};



//------------------------------------------
// Recv Event
//------------------------------------------
class RecvEvent : public IOCPEvent
{
public:
    RecvEvent() : IOCPEvent(EventType::Recv) {}

private:
    // TODO
};


//------------------------------------------
// Send Event
//------------------------------------------
class SendEvent : public IOCPEvent
{
public:
    SendEvent() : IOCPEvent(EventType::Send) {}

    Vector<SendBufferRef> m_vSendBuffers;

private:
    // TODO
};

