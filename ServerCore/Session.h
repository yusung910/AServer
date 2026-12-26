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
        MAX_PENDING_SEND_BYTES = 256 * 1024
    };

public:
    Session();
    virtual ~Session();

public:
    //외부에서 사용할 함수들
    void Send(SendBufferRef pBuffer);

    //서버간 연결해야할 필요가 생길 수 있음
    bool Connect();

    void Disconnect(const WCHAR* szCause);
    std::shared_ptr<Service> GetService() { return m_pService.lock(); }
    void SetService(std::shared_ptr<Service> pService) { m_pService = pService; }

public:
    //세션 정보 관련
    void SetNetworkAddress(NetworkAddress cAddr) { m_cNetAddr = cAddr; }
    NetworkAddress GetNetworkAddress() { return m_cNetAddr; }
    SOCKET GetSocket() { return m_hSocket; }
    bool IsConnected() { return m_bConnected; }
    SessionRef GetSessionRef() { return std::static_pointer_cast<Session>(shared_from_this()); }
    uint64 GetSessionID() const { return m_i64SessionID; }
private:
    //interface
    virtual HANDLE GetHandle() override;
    virtual void Dispatch(class IOCPEvent* pIocpEvent, int32 iNumOfBytes = 0) override;

private:
    //전송관련
    bool RegisterConnect();
    void RegisterRecv();
    void RegisterSend();
    bool RegisterDisconnect();

    void ProcessConnect();
    void ProcessRecv(int32 iNumOfBytes);
    void ProcessSend(int32 iNumOfBytes);
    void ProcessDisconnect();
    void ProcessError(IOCPEvent* pIocpEvent, int32 iErrorCode);

    void HandleError(int32 iErrorCode);

protected:
    // 컨텐츠 코드에서 오버로딩 함수
    virtual void OnConnected() {}
    virtual int32 OnRecv(BYTE* pBuffer, int32 iLen) { return iLen; }
    virtual void OnSend(int32 iLen) {}
    virtual void OnConnectFailed(int32 iErrorCode) {}
    virtual void OnDisconnected() {}
    virtual uint64 GetDBKey() { return m_i64SessionID; }
private:
    //shared_ptr의 순환을 방지하기 위한 weak_ptr을 사용
    std::weak_ptr<Service> m_pService;

    SOCKET m_hSocket = INVALID_SOCKET;
    NetworkAddress m_cNetAddr = {};
    Atomic<bool> m_bConnected = false;
    uint64 m_i64SessionID = 0;

private:
    USE_LOCK;

    // 수신 관련
    RecvBuffer m_cRecvBuffer;

    // 송신 관련
    Queue<SendBufferRef> m_qSendQueue;
    Atomic<bool> m_bSendRegistered = false;
    int64 m_i64PendingSendBytes = 0;   // 큐 대기 + 전송 중, WRITE_LOCK 안에서만 접근

private:
    // IOCPEvent 재사용
    ConnectEvent m_cConnectEvent;
    DisconnectEvent m_cDisconnectEvent;
    RecvEvent m_cRecvEvent;
    SendEvent m_cSendEvent;
};

//----------------------------------------------------------
// Packet Session
//----------------------------------------------------------
struct PacketHeader
{
    uint16 m_iSize;
    uint16 m_iId; //프로토콜 ID, 패킷을 구분하기 위한 uniqueID
};

//[Size(2Byte)][ID(2Byte)][Data...]

class PacketSession : public Session
{
public:
    PacketSession();
    virtual ~PacketSession();

    PacketSessionRef GetPacketSessionRef() { return std::static_pointer_cast<PacketSession>(shared_from_this()); }

protected:
    virtual int32 OnRecv(BYTE* pBuffer, int32 iLen) sealed;
    virtual void OnRecvPacket(BYTE* pBuffer, int32 iLen) abstract;
};