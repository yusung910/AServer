#include "pch.h"
#include "ServerPacketHandler.h"

PacketHandlerFunc g_arrPacketHandler[UINT16_MAX];

bool INVALID(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
{
    PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
    // TODO : Log
    return false;
}

bool Handle_SCHostHelloAck(PacketSessionRef& pSession, Protocol::SCHostHelloAck& cPkt)
{
    // TODO
    return true;
}

bool Handle_SCLoginAck(PacketSessionRef& pSession, Protocol::SCLoginAck& cPkt)
{
    if (cPkt.issuccess() == false)
        std::cout << "Login Failed!!" << std::endl;
    
    if (cPkt.playerinfo_size() == 0)
        std::cout << "No player info available." << std::endl;

    Protocol::CSEnterGameReq cEnterGameReq;
    cEnterGameReq.set_playerid(0);
    auto pSendBuffer = ServerPacketHandler::MakeSendBuffer(cEnterGameReq);
    pSession->Send(pSendBuffer);

    return true;
}

bool Handle_SCEnterGameAck(PacketSessionRef& pSession, Protocol::SCEnterGameAck& cPkt)
{
    // TODO
    return true;
}

bool Handle_SCChatAck(PacketSessionRef& pSession, Protocol::SCChatAck& cPkt)
{
    // TODO
    return true;
}
