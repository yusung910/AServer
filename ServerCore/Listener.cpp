#include "pch.h"
#include "Listener.h"
#include "SocketUtils.h"
#include "IOCPEvent.h"
#include "Session.h"
#include "Service.h"

Listener::~Listener()
{
    SocketUtils::Close(m_hSocket);

    for (AcceptEvent* pEvt : m_vAcceptEvents)
    {
        //To do
        xdelete(pEvt);
    }
}

bool Listener::StartAccept(ServerServiceRef pService)
{
    m_pService = pService;
    if (m_pService == nullptr)
        return false;

    m_hSocket = SocketUtils::CreateSocket();
    if (m_hSocket == INVALID_SOCKET)
        return false;

    if (m_pService->GetIOCPCore()->Register(shared_from_this()) == false)
        return false;

    if (SocketUtils::SetReuseAddress(m_hSocket, true) == false)
        return false;

    if (SocketUtils::SetLinger(m_hSocket, 0, 0) == false)
        return false;

    if (SocketUtils::Bind(m_hSocket, pService->GetNetworkAddress()) == false)
        return false;

    if (SocketUtils::Listen(m_hSocket) == false)
        return false;

    const int32 iAcceptCount = m_pService->GetMaxSessionCount();
    for (int32 i = 0; i < iAcceptCount; i++)
    {
        AcceptEvent* pAcceptEvent = xnew<AcceptEvent>();

        //이 방법은 난리남
        //acceptEvent->session = std::shared_ptr<IOCPObject>(this);

        pAcceptEvent->m_pOwner = shared_from_this();
        m_vAcceptEvents.push_back(pAcceptEvent);
        RegisterAccept(pAcceptEvent);
    }
    return true;
}

void Listener::CloseSocket()
{
    if (m_bIsClosed.exchange(true))
        return;
    SocketUtils::Close(m_hSocket);
}

void Listener::Release()
{
    for (AcceptEvent* pEvt : m_vAcceptEvents)
    {
        pEvt->m_pOwner = nullptr;
        pEvt->m_pSession = nullptr;
    }
    m_pService = nullptr;
}

HANDLE Listener::GetHandle()
{
    return reinterpret_cast<HANDLE>(m_hSocket);
}

void Listener::Dispatch(IOCPEvent* pIocpEvent, int32 iNumOfBytes)
{
    ASSERT_CRASH(pIocpEvent->m_eEventType == EventType::Accept);

    AcceptEvent* pAcceptEvent = static_cast<AcceptEvent*>(pIocpEvent);

    if (pIocpEvent->m_iErrorCode != 0)
    {
        if (m_bIsClosed.load() == false)
            RegisterAccept(pAcceptEvent);       // 실패한 accept는 버리고 다시 대기
        return;
    }

    ProcessAccept(pAcceptEvent);
}

void Listener::RegisterAccept(AcceptEvent* pAcceptEvent)
{
    if (m_bIsClosed.load())
        return;
    SessionRef pSession = m_pService->CreateSession(); // Register IOCP

    pAcceptEvent->Init();
    pAcceptEvent->m_pSession = pSession;
    DWORD iBytesReceived = 0;

    if (false == SocketUtils::s_fnAcceptEx(m_hSocket, pSession->GetSocket(), pSession->m_cRecvBuffer.WritePos(), 0, sizeof(SOCKADDR_IN) + 16, sizeof(SOCKADDR_IN) + 16, OUT & iBytesReceived, static_cast<LPOVERLAPPED>(pAcceptEvent)))
    {
        const int32 iErrorCode = ::WSAGetLastError();
        if (iErrorCode != WSA_IO_PENDING)
        {
            //To do 에러 로그 기록
            
            // 다시 RegisterAccept 시도
            RegisterAccept(pAcceptEvent);
        }
    }
}

void Listener::ProcessAccept(AcceptEvent* pAcceptEvent)
{
    if (m_bIsClosed.load())
        return;
    //Client의 연결 요청을 받기 전에 생성해놓은 Session객체를 호출
    SessionRef pSession = pAcceptEvent->m_pSession;
    if (false == SocketUtils::SetUpdateAcceptSocket(pSession->GetSocket(), m_hSocket))
    {
        RegisterAccept(pAcceptEvent);
        return;
    }

    SOCKADDR_IN cSockAddress;
    int32 iSizeOfSockAddr = sizeof(cSockAddress);

    if (SOCKET_ERROR == ::getpeername(pSession->GetSocket(), OUT reinterpret_cast<SOCKADDR*>(&cSockAddress), &iSizeOfSockAddr))
    {
        RegisterAccept(pAcceptEvent);
        return;
    }

    //접속 클라 정보 호출해서 Session 객체의 Address에 저장
    pSession->SetNetworkAddress(NetworkAddress(cSockAddress));

    //세션 접속
    pSession->ProcessConnect();

    // To do

    RegisterAccept(pAcceptEvent);
}
