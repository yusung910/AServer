
#pragma once
#include "NetworkAddress.h"

//----------------------------------------------------------
// SoketUtils
//----------------------------------------------------------
class SocketUtils
{
public:
    static LPFN_CONNECTEX s_fnConnectEx;
    static LPFN_DISCONNECTEX s_fnDisconnectEx;
    static LPFN_ACCEPTEX s_fnAcceptEx;

public:
    static void Init();
    static void Clear();

    static bool BindWindowsFunction(SOCKET hSocket, GUID cGuid, LPVOID* pFn);
    static SOCKET CreateSocket();

    static bool SetLinger(SOCKET hSocket, uint16 iOnoff, uint16 iLinger);
    static bool SetReuseAddress(SOCKET hSocket, bool bFlag);
    static bool SetRecvBufferSize(SOCKET hSocket, int32 iSize);
    static bool SetSendBufferSize(SOCKET hSocket, int32 iSize);
    static bool SetTcpNoDelay(SOCKET hSocket, bool bFlag);
    static bool SetUpdateAcceptSocket(SOCKET hSocket, SOCKET hListenSocket);

    static bool Bind(SOCKET hSocket, NetworkAddress cNetAddr);
    static bool BindAnyAddress(SOCKET hSocket, uint16 iPort);
    static bool Listen(SOCKET hSocket, int32 iBacklog = SOMAXCONN);
    static void Close(SOCKET& hSocket);

};

template<typename T>
static inline bool SetSocketOption(SOCKET hSocket, int32 iLevel, int32 iOptName, T OptVal)
{
    return SOCKET_ERROR != ::setsockopt(hSocket, iLevel, iOptName, reinterpret_cast<char*>(&OptVal), sizeof(OptVal));
}