#include "pch.h"
#include "Service.h"
#include "Session.h"
Service::Service(ServiceType eType
    , NetworkAddress cAddress
    , IOCPCoreRef pCore
    , SessionFactory fnFactory
    , int32 iMaxSessionCount)
    :m_eType(eType), m_cNetAddr(cAddress), m_pIocpCore(pCore), m_fnSessionFactory(fnFactory), m_iMaxSessionCount(iMaxSessionCount)
{


}

Service::~Service()
{
}



void Service::CloseService()
{
    //to do
}

void Service::Broadcast(SendBufferRef pSendBuffer)
{
    WRITE_LOCK;
    for (const auto& session : m_setSessions)
    {
        session->Send(pSendBuffer);
    }
}

SessionRef Service::CreateSession()
{
    SessionRef pSession = m_fnSessionFactory();
    pSession->SetService(shared_from_this());
    if (m_pIocpCore->Register(pSession) == false)
        return nullptr;

    return pSession;
}

void Service::AddSession(SessionRef pSession)
{
    WRITE_LOCK;
    m_iSessionCount++;
    m_setSessions.insert(pSession);

}

void Service::ReleaseSession(SessionRef pSession)
{
    WRITE_LOCK;
    ASSERT_CRASH(m_setSessions.erase(pSession) != 0);
    m_iSessionCount--;
}


//-------------------------------------------------
// ClientService
//-------------------------------------------------
ClientService::ClientService(NetworkAddress cTargetAddr, IOCPCoreRef pCore, SessionFactory fnFactory, int32 iMaxSessionCount)
    :Service(ServiceType::Client, cTargetAddr, pCore, fnFactory, iMaxSessionCount)
{
}

bool ClientService::Start()
{
    if(CanStart() == false)
        return false;

    const int32 iSessionCount = GetMaxSessionCount();
    for (int32 i = 0; i < iSessionCount; i++)
    {
        SessionRef pSession = CreateSession();
        if (pSession->Connect() == false)
            return false;
    }

    return true;
}


//-------------------------------------------------
// ServerService
//-------------------------------------------------
ServerService::ServerService(NetworkAddress cAddr, IOCPCoreRef pCore, SessionFactory fnFactory, int32 iMaxSessionCount)
    :Service(ServiceType::Server, cAddr, pCore, fnFactory, iMaxSessionCount)
{
}

bool ServerService::Start()
{
    if (CanStart() == false)
        return false;

    m_pListener = MakeShared<Listener>();

    if (m_pListener == nullptr)
        return false;

    ServerServiceRef pService = std::static_pointer_cast<ServerService>(shared_from_this());
    if (m_pListener->StartAccept(pService) == false)
        return false;

    return true;
}

void ServerService::CloseService()
{
    Service::CloseService();
}