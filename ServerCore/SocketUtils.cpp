#include "pch.h"
#include "SocketUtils.h"

//----------------------------------------------------------
// SoketUtils
//----------------------------------------------------------
LPFN_CONNECTEX SocketUtils::s_fnConnectEx = nullptr;
LPFN_DISCONNECTEX SocketUtils::s_fnDisconnectEx = nullptr;
LPFN_ACCEPTEX SocketUtils::s_fnAcceptEx = nullptr;

void SocketUtils::Init()
{
    WSADATA cWsaData;
    ASSERT_CRASH(::WSAStartup(MAKEWORD(2, 2), OUT & cWsaData) == 0);

    // 런타임에 주소 얻어오는 API
    SOCKET hDummySocket = CreateSocket();
    ASSERT_CRASH(BindWindowsFunction(hDummySocket, WSAID_CONNECTEX, reinterpret_cast<LPVOID*>(&s_fnConnectEx)));
    ASSERT_CRASH(BindWindowsFunction(hDummySocket, WSAID_DISCONNECTEX, reinterpret_cast<LPVOID*>(&s_fnDisconnectEx)));
    ASSERT_CRASH(BindWindowsFunction(hDummySocket, WSAID_ACCEPTEX, reinterpret_cast<LPVOID*>(&s_fnAcceptEx)));
    Close(hDummySocket);
}

void SocketUtils::Clear()
{
    ::WSACleanup();
}

bool SocketUtils::BindWindowsFunction(SOCKET hSocket, GUID cGuid, LPVOID* pFn)
{
    DWORD iBytes = 0;

    //ConnectEX, DisconnectEx, AcceptEx의 포인터 주소를 반환하는 함수
    //자

    return SOCKET_ERROR != ::WSAIoctl(hSocket, SIO_GET_EXTENSION_FUNCTION_POINTER, &cGuid, sizeof(cGuid), pFn, sizeof(*pFn), OUT & iBytes, NULL, NULL);
}

SOCKET SocketUtils::CreateSocket()
{
    return ::WSASocket(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);
}

bool SocketUtils::SetLinger(SOCKET hSocket, uint16 iOnoff, uint16 iLinger)
{
    LINGER cOption;
    cOption.l_onoff = iOnoff;
    cOption.l_linger = iLinger;
    return SetSocketOption(hSocket, SOL_SOCKET, SO_LINGER, cOption);
}

bool SocketUtils::SetReuseAddress(SOCKET hSocket, bool bFlag)
{
    return SetSocketOption(hSocket, SOL_SOCKET, SO_REUSEADDR, bFlag);
}

bool SocketUtils::SetRecvBufferSize(SOCKET hSocket, int32 iSize)
{
    return SetSocketOption(hSocket, SOL_SOCKET, SO_RCVBUF, iSize);
}

bool SocketUtils::SetSendBufferSize(SOCKET hSocket, int32 iSize)
{
    return SetSocketOption(hSocket, SOL_SOCKET, SO_SNDBUF, iSize);
}

bool SocketUtils::SetTcpNoDelay(SOCKET hSocket, bool bFlag)
{
    return SetSocketOption(hSocket, IPPROTO_TCP, TCP_NODELAY, bFlag);
}

//ListenSocket의 특성을 ClientSocket에 그대로 적용
bool SocketUtils::SetUpdateAcceptSocket(SOCKET hSocket, SOCKET hListenSocket)
{
    return SetSocketOption(hSocket, SOL_SOCKET, SO_UPDATE_ACCEPT_CONTEXT, hListenSocket);
}

bool SocketUtils::Bind(SOCKET hSocket, NetworkAddress cNetAddr)
{
    return SOCKET_ERROR != ::bind(hSocket, reinterpret_cast<const SOCKADDR*>(&cNetAddr.GetSockAddr()), sizeof(SOCKADDR_IN));
}

bool SocketUtils::BindAnyAddress(SOCKET hSocket, uint16 iPort)
{
    SOCKADDR_IN cMyAddr;
    cMyAddr.sin_family = AF_INET;
    cMyAddr.sin_addr.s_addr = ::htonl(INADDR_ANY);
    cMyAddr.sin_port = ::htons(iPort);


    return SOCKET_ERROR != ::bind(hSocket, reinterpret_cast<const SOCKADDR*>(&cMyAddr), sizeof(cMyAddr));
}

bool SocketUtils::Listen(SOCKET hSocket, int32 iBacklog)
{
    return SOCKET_ERROR != ::listen(hSocket, iBacklog);
}

void SocketUtils::Close(SOCKET& hSocket)
{
    if(hSocket != INVALID_SOCKET)
        ::closesocket(hSocket);
    hSocket = INVALID_SOCKET;
}

