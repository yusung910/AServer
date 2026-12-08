#pragma once
#include "NetworkAddress.h"
#include "IOCPCore.h"
#include "Listener.h"
#include <functional>

enum class ServiceType :uint8
{
    Server,
    Client
};

//-------------------------------------------------
// Service
//-------------------------------------------------
//반환값이 SessionRef, 인자값이 void
using SessionFactory = std::function<SessionRef(void)>;

class Service : public std::enable_shared_from_this<Service>
{
public:
    Service(ServiceType eType, NetworkAddress cAddress, IOCPCoreRef pCore, SessionFactory fnFactory, int32 iMaxSessionCount = 1);

    virtual bool Start() abstract;
    virtual ~Service();
    virtual void CloseService();
    virtual void ReleaseService() {};

    bool CanStart() { return m_fnSessionFactory != nullptr; };
    void SetSessionFactory(SessionFactory fnFunc) { m_fnSessionFactory = fnFunc; }

    void Broadcast(SendBufferRef pSendBuffer);
    SessionRef CreateSession();
    void AddSession(SessionRef pSession);
    void ReleaseSession(SessionRef pSession);
    int32 GetCurrentSessionCount() { return m_iSessionCount; }
    int32 GetMaxSessionCount() { return m_iMaxSessionCount; }

public:
    ServiceType GetServiceType() { return m_eType; }
    NetworkAddress GetNetworkAddress() { return m_cNetAddr; }
    IOCPCoreRef& GetIOCPCore() { return m_pIocpCore; }
    Map<uint64, SessionRef> GetSessions()
    {
        WRITE_LOCK;
        return m_mapSessions;
    }

protected:
    USE_LOCK;

    ServiceType m_eType;
    NetworkAddress m_cNetAddr = {};
    IOCPCoreRef m_pIocpCore;

    Atomic<int32> m_iSessionCount = 0;
    int32 m_iMaxSessionCount = 0;
    SessionFactory m_fnSessionFactory;

    Map<uint64, SessionRef> m_mapSessions;
};

//-------------------------------------------------
// ClientService
//-------------------------------------------------
class ClientService : public Service
{
public:
    ClientService(NetworkAddress cTargetAddr, IOCPCoreRef pCore, SessionFactory fnFactory, int32 iMaxSessionCount = 1);
    virtual ~ClientService() {};
    virtual bool Start() override;
    virtual void ReleaseService() override;
};

//-------------------------------------------------
// ServerService
//-------------------------------------------------
class ServerService : public Service
{
public:
    ServerService(NetworkAddress cAddr, IOCPCoreRef pCore, SessionFactory fnFactory, int32 iMaxSessionCount = 1);
    virtual ~ServerService() {};
    virtual bool Start() override;
    virtual void CloseService() override;
    virtual void ReleaseService() override;
private:
    ListenerRef m_pListener = nullptr;
};
