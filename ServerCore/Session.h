#pragma once
#include "IOCPCore.h"
#include "IOCPEvent.h"
#include "NetworkAddress.h"
#include "RecvBuffer.h"

class Service;
//----------------------------------------------------------
// Session
//----------------------------------------------------------
class Session : public IOCPObject
{
    friend class Listener;
    friend class IOCPCore;
    friend class Service;
    enum
    {
        BUFFER_SIZE = 0x10000, //64kb;
    };

public:
    Session();
    virtual ~Session();

public:
    //외부에서 사용할 함수들
    void Send(SendBufferRef buffer);

    //서버간 연결해야할 필요가 생길 수 있음
    bool Connect();

    void Disconnect(const WCHAR* cause);
    std::shared_ptr<Service> GetService() { return _service.lock(); }
    void SetService(std::shared_ptr<Service> service) { _service = service; }

public:
    //세션 정보 관련
    void SetNetworkAddress(NetworkAddress addr) { _netAddr = addr; }
    NetworkAddress GetNetworkAddress() { return _netAddr; }
    SOCKET GetSocket() { return _socket; }
    bool IsConnected() { return _connected; }
    SessionRef GetSessionRef() { return std::static_pointer_cast<Session>(shared_from_this()); }

private:
    //interface
    virtual HANDLE GetHandle() override;
    virtual void Dispatch(class IOCPEvent* iocpEvent, int32 numOfBytes = 0) override;

private:
    //전송관련
    bool RegisterConnect();
    void RegisterRecv();
    void RegisterSend();
    bool RegisterDisconnect();

    void ProcessConnect();
    void ProcessRecv(int32 numOfBytes);
    void ProcessSend(int32 numOfBytes);
    void ProcessDisconnect();

    void HandleError(int32 errorCode);

protected:
    // 컨텐츠 코드에서 오버로딩 함수
    virtual void OnConnected() {}
    virtual int32 OnRecv(BYTE* buffer, int32 len) { return len; }
    virtual void OnSend(int32 len) {}
    virtual void OnDisconnected() {}

private:
    //shared_ptr의 순환을 방지하기 위한 weak_ptr을 사용
    std::weak_ptr<Service> _service;

    SOCKET _socket = INVALID_SOCKET;
    NetworkAddress _netAddr = {};
    Atomic<bool> _connected = false;

private:
    USE_LOCK;

    // 수신 관련
    RecvBuffer _recvBuffer;

    // 송신 관련
    Queue<SendBufferRef> _sendQueue;
    Atomic<bool> _sendRegistered = false;

private:
    // IOCPEvent 재사용
    ConnectEvent _connectEvent;
    DisconnectEvent _disconnectEvent;
    RecvEvent _recvEvent;
    SendEvent _sendEvent;
};

//----------------------------------------------------------
// Packet Session
//----------------------------------------------------------
struct PacketHeader
{
    uint16 size;
    uint16 id; //프로토콜 ID, 패킷을 구분하기 위한 uniqueID
};

//[Size(2Byte)][ID(2Byte)][Data...]

class PacketSession : public Session
{
public:
    PacketSession();
    virtual ~PacketSession();

    PacketSessionRef GetPacketSessionRef() { return std::static_pointer_cast<PacketSession>(shared_from_this()); }

protected:
    virtual int32 OnRecv(BYTE* buffer, int32 len) sealed;
    virtual void OnRecvPacket(BYTE* buffer, int32 len) abstract;
};