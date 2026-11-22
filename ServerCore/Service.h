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
    Service(ServiceType type, NetworkAddress address, IOCPCoreRef core, SessionFactory factory, int32 maxSessionCount = 1);

    virtual bool Start() abstract;
    virtual ~Service();
    virtual void CloseService();

    bool CanStart() { return _sessionFactory != nullptr; };
    void SetSessionFactory(SessionFactory func) { _sessionFactory = func; }

    SessionRef CreateSession();
    void AddSession(SessionRef session);
    void ReleaseSession(SessionRef session);
    int32 GetCurrentSessionCount() { return _sessionCount; }
    int32 GetMaxSessionCount() { return _maxSessionCount; }

public:
    ServiceType GetServiceType() { return _type; }
    NetworkAddress GetNetworkAddress() { return _netAddr; }
    IOCPCoreRef& GetIOCPCore() { return _iocpCore; }


protected:
    USE_LOCK;

    ServiceType _type;
    NetworkAddress _netAddr = {};
    IOCPCoreRef _iocpCore;

    Set<SessionRef> _sessions;
    int32 _sessionCount = 0;
    int32 _maxSessionCount = 0;
    SessionFactory _sessionFactory;

};

//-------------------------------------------------
// ClientService
//-------------------------------------------------
class ClientService : public Service
{
public:
    ClientService(NetworkAddress targetAddr, IOCPCoreRef core, SessionFactory factory, int32 maxSessionCount = 1);
    virtual ~ClientService() {};
    virtual bool Start() override;
};

//-------------------------------------------------
// ServerService
//-------------------------------------------------
class ServerService : public Service
{
public:
    ServerService(NetworkAddress addr, IOCPCoreRef core, SessionFactory factory, int32 maxSessionCount = 1);
    virtual ~ServerService() {};
    virtual bool Start() override;
    virtual void CloseService();

private:
    ListenerRef _listener = nullptr;
};
