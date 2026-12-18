#include "pch.h"
#include "Session.h"
#include "Service.h"
#include "SocketUtils.h"

Session::Session() : m_cRecvBuffer(BUFFER_SIZE)
{
    static Atomic<uint64> s_i64SessionIDGen = 1;
    m_i64SessionID = s_i64SessionIDGen.fetch_add(1);
    m_hSocket = SocketUtils::CreateSocket();
}

Session::~Session()
{
    SocketUtils::Close(m_hSocket);
}

void Session::Send(SendBufferRef pBuffer)
{
    if (IsConnected() == false)
        return;

    bool bRegisterSend = false;
    bool bOverflow = false;
    // 현재 RegisterSend가 걸리지 않은 상태일 경우, 걸어준다
    {
        //락 생성
        WRITE_LOCK;
        const int64 i64Size = pBuffer->WriteSize();
        if (m_i64PendingSendBytes + i64Size > MAX_PENDING_SEND_BYTES)
        {
            bOverflow = true;
        }
        else
        {
            m_i64PendingSendBytes += i64Size;
            m_qSendQueue.push(pBuffer);

            // bool _sendRegistered의 값이 true로 바뀌기 전에 false 일 경우
            // RegisterSend()를 실행
            if (m_bSendRegistered.exchange(true) == false)
                bRegisterSend = true;

        }


        //락 해제
    }

    if (bOverflow)
    {
        // 패킷 사이즈 오버플로우
        Disconnect(L"Send Queue Size Overflow");
        return;
    }

    if(bRegisterSend)
        RegisterSend();
}


bool Session::Connect()
{
    return RegisterConnect();
}

void Session::Disconnect(const WCHAR* szCause)
{
    if (m_bConnected.exchange(false) == false)
        return;

    if (false == RegisterDisconnect())
    {
        ProcessDisconnect();
    };
}

HANDLE Session::GetHandle()
{
    return reinterpret_cast<HANDLE>(m_hSocket);
}

void Session::Dispatch(IOCPEvent* pIocpEvent, int32 iNumOfBytes)
{
    if (pIocpEvent->m_iErrorCode != 0)
    {
        ProcessError(pIocpEvent, pIocpEvent->m_iErrorCode);
        return;
    }

    switch (pIocpEvent->m_eEventType)
    {
    case EventType::Connect:
        ProcessConnect();
        break;
    case EventType::Disconnect:
        ProcessDisconnect();
        break;
    case EventType::Recv:
        ProcessRecv(iNumOfBytes);
        break;
    case EventType::Send:
        ProcessSend(iNumOfBytes);
        break;
    }
}

bool Session::RegisterConnect()
{
    if (IsConnected())
        return false;

    if (GetService()->GetServiceType() != ServiceType::Client)
        return false;


    if (SocketUtils::SetReuseAddress(m_hSocket, true) == false)
        return false;

    //어떤 포트여도 상관 없음
    if (SocketUtils::BindAnyAddress(m_hSocket, 0) == false)
        return false;

    m_cConnectEvent.Init();
    m_cConnectEvent.m_pOwner = shared_from_this();

    DWORD iNumOfBytes = 0;
    //목적지 주소
    SOCKADDR_IN cSockAddr = GetService()->GetNetworkAddress().GetSockAddr();

    if (false == SocketUtils::s_fnConnectEx(m_hSocket, reinterpret_cast<SOCKADDR*>(&cSockAddr), sizeof(cSockAddr), nullptr, 0, &iNumOfBytes, &m_cConnectEvent))
    {
        int32 iErrorCode = ::WSAGetLastError();
        if (iErrorCode != WSA_IO_PENDING)
        {
            m_cConnectEvent.m_pOwner = nullptr; //release_ref
            return false;
        }
    };

    return true;
}

void Session::RegisterRecv()
{
    if (IsConnected() == false)
        return;
    
    m_cRecvEvent.Init();
    m_cRecvEvent.m_pOwner = shared_from_this();

    WSABUF cWsaBuf;
    cWsaBuf.buf = reinterpret_cast<char*>(m_cRecvBuffer.WritePos());
    cWsaBuf.len = m_cRecvBuffer.FreeSize();

    DWORD iNumOfBytes = 0;
    DWORD iFlags = 0;

    if (SOCKET_ERROR == ::WSARecv(m_hSocket, &cWsaBuf, 1, OUT &iNumOfBytes, OUT &iFlags, &m_cRecvEvent, nullptr))
    {
        int32 iErrorCode = ::WSAGetLastError();
        if (iErrorCode != WSA_IO_PENDING)
        {
            // 소켓 통신 에러 발생
            HandleError(iErrorCode);
            m_cRecvEvent.m_pOwner = nullptr; //Release_REF
        }
    }
}

void Session::RegisterSend()
{
    if (IsConnected() == false)
        return;

    m_cSendEvent.Init();
    m_cSendEvent.m_pOwner = shared_from_this();

    // 보낼 데이터를 SendEvent에 등록
    {
        WRITE_LOCK;

        int32 iWriteSize = 0;
        while (m_qSendQueue.empty() == false)
        {
            SendBufferRef pSendBuffer = m_qSendQueue.front();

            iWriteSize += pSendBuffer->WriteSize();

            m_qSendQueue.pop();
            m_cSendEvent.m_vSendBuffers.push_back(pSendBuffer);
        }
    }


    //Scatter - Gather (흩어져 있는 데이터들을 모아서 한번에 보낸다)
    Vector<WSABUF> vWsaBuffers;
    vWsaBuffers.reserve(m_cSendEvent.m_vSendBuffers.size());
    for(SendBufferRef pSendBuffer : m_cSendEvent.m_vSendBuffers)
    {
        WSABUF cWsaBuf;
        cWsaBuf.buf = reinterpret_cast<char*>(pSendBuffer->Buffer());
        cWsaBuf.len = static_cast<LONG>(pSendBuffer->WriteSize());
        vWsaBuffers.push_back(cWsaBuf);
    }


    DWORD iNumOfBytes = 0;
    if (SOCKET_ERROR == ::WSASend(m_hSocket, vWsaBuffers.data(), static_cast<DWORD>(vWsaBuffers.size()), OUT & iNumOfBytes, 0, &m_cSendEvent, nullptr))
    {
        int32 iErrorCode = ::WSAGetLastError();
        if (iErrorCode != WSA_IO_PENDING)
        {
            // 소켓 통신 에러 발생
            HandleError(iErrorCode);
            m_cSendEvent.m_pOwner = nullptr; //Release_REF
            m_cSendEvent.m_vSendBuffers.clear(); //Release_REF
            m_bSendRegistered.store(false);
        }
    }
}

bool Session::RegisterDisconnect()
{
    m_cDisconnectEvent.Init();
    m_cDisconnectEvent.m_pOwner = shared_from_this();
    if (false == SocketUtils::s_fnDisconnectEx(m_hSocket, &m_cDisconnectEvent, TF_REUSE_SOCKET, 0))
    {
        int32 iErrorCode = ::WSAGetLastError();
        if (iErrorCode != WSA_IO_PENDING)
        {
            // 소켓 통신 에러 발생
            m_cDisconnectEvent.m_pOwner = nullptr; //Release_REF
            return false;
        }
    }
    return true;
}

void Session::ProcessConnect()
{
    m_cConnectEvent.m_pOwner = nullptr;

    m_bConnected.store(true);
    
    //세션 등록
    GetService()->AddSession(GetSessionRef());

    // 컨텐츠 코드에서 오버라이딩
    OnConnected();

    //수신 등록
    RegisterRecv();

}

void Session::ProcessRecv(int32 iNumOfBytes)
{
    m_cRecvEvent.m_pOwner = nullptr; //Release_REF
    if (iNumOfBytes == 0)
    {
        Disconnect(L"Recv Byte is Zero");
        return;
    }

    if (m_cRecvBuffer.OnWrite(iNumOfBytes) == false)
    {
        Disconnect(L"OnWrite Overflow");
        return;
    }

    int32 iDataSize = m_cRecvBuffer.DataSize();
    int32 iProcessLen = OnRecv(m_cRecvBuffer.ReadPos(), iDataSize);

    if (iProcessLen < 0 ||
        iDataSize < iProcessLen ||
        m_cRecvBuffer.OnRead(iProcessLen) == false)
    {
        Disconnect(L"OnRead Overflow");
        return;
    }

    // 컨텐츠 코드에서 오버로딩
    m_cRecvBuffer.Clean();

    //수신등록
    RegisterRecv();

}

void Session::ProcessSend(int32 iNumOfBytes)
{
    m_cSendEvent.m_pOwner = nullptr; //ReleaseRef
    m_cSendEvent.m_vSendBuffers.clear(); // Release Ref
    if (iNumOfBytes == 0)
    {
        Disconnect(L"Send Byte is Zero");
        return;
    }

    // 컨텐츠 코드에서 오버로딩
    OnSend(iNumOfBytes);

    WRITE_LOCK;
    m_i64PendingSendBytes -= iNumOfBytes;
    if (m_qSendQueue.empty())
        m_bSendRegistered.store(false);
    else
        RegisterSend();
}

void Session::ProcessDisconnect()
{
    //-------------------------------------------------
    OnDisconnected(); // 컨텐츠 코드에서 재정의
    GetService()->ReleaseSession(GetSessionRef());
    //-------------------------------------------------

    m_cDisconnectEvent.m_pOwner = nullptr;
}

void Session::ProcessError(IOCPEvent* pIocpEvent, int32 iErrorCode)
{
    switch (pIocpEvent->m_eEventType)
    {
    case EventType::Connect:
    {
        OnConnectFailed(iErrorCode);
        pIocpEvent->m_pOwner = nullptr;
        return;
    }
    case EventType::Disconnect:
    {
        ProcessDisconnect();                    // DisconnectEx가 실패해도 정리는 해야 함 (owner 해제 포함)
        return;
    }
    case EventType::Send:
    {
        m_cSendEvent.m_vSendBuffers.clear();
        break;
    }
    default:
        break;
    }
    pIocpEvent->m_pOwner = nullptr;             // 실패한 그 이벤트의 참조만 해제
    HandleError(iErrorCode);                    // Disconnect 호출 (Connect 실패라면 m_bConnected가 false라 바로 리턴)
}

void Session::HandleError(int32 iErrorCode)
{
    switch (iErrorCode)
    {
    case WSAECONNRESET:
    case WSAECONNABORTED:
        break;
    default:
        //to do:추후 스레드로 로그를 기록하게끔 변경
        break;
    }
    Disconnect((L"HandleError : " + std::to_wstring(iErrorCode)).c_str());
}



//----------------------------------------------------------
// Packet Session
//----------------------------------------------------------

PacketSession::PacketSession()
{
}
PacketSession::~PacketSession()
{

}

//[Size(2Byte)][ID(2Byte)][Data...][Size(2Byte)][ID(2Byte)][Data...]
int32 PacketSession::OnRecv(BYTE* pBuffer, int32 iLen)
{
    int32 iProcessLen = 0;

    while (true)
    {
        int32 iDataSize = iLen - iProcessLen;

        // 최소한 헤더는 파싱 가능해야함. 헤더 크기는 4byte
        if (iDataSize < sizeof(PacketHeader))
            break;

        PacketHeader cHeader = *(reinterpret_cast<PacketHeader*>(&pBuffer[iProcessLen]));
        if (cHeader.m_iSize < sizeof(PacketHeader))
            return -1;
        //헤더에 기록된 패킷 크기를 파싱 할 수 있어야 한다.
        if (iDataSize < cHeader.m_iSize)
            break;

        //패킷 파싱 성공
        OnRecvPacket(&pBuffer[iProcessLen], cHeader.m_iSize);

        iProcessLen += cHeader.m_iSize;
    }
    return iProcessLen;
}