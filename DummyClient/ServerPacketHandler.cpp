#include "pch.h"
#include "ServerPacketHandler.h"
#include "ClientSession.h"

PacketHandlerFunc g_arrPacketHandler[UINT16_MAX + 1];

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
    

    if (cPkt.issuccess())
    {
        auto pClientSession = std::static_pointer_cast<ClientSession>(pSession);
        pClientSession->m_bEntered.store(true);
        pClientSession->m_i64AccountSeq = cPkt.playerinfo().id();
    }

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
    std::cout << "[ " << cPkt.playerinfo().name() << " ] : " << cPkt.message() << std::endl;
    return true;
}
