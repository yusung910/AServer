#include "pch.h"
#include "ClientPacketHandler.h"
#include "PlayerSession.h"
#include "PC.h"
#include "DBManager.h"
#include "Login.h"
#include "Lobby.h"
#include "Zone.h"

PacketHandlerFunc g_arrPacketHandler[UINT16_MAX + 1];

bool INVALID(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
{
    PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
    // TODO : Log
    return false;
}

bool Handle_CSHostHelloReq(PacketSessionRef& pSession, Protocol::CSHostHelloReq& cPkt)
{
    // TODO
    return true;
}

bool Handle_CSLoginReq(PacketSessionRef& pSession, Protocol::CSLoginReq& cPkt)
{
    if (pSession == nullptr)
        return false;
    
    g_pLogin->DoAsync([pSession, cPkt]() { g_pLogin->OnCSLoginReq(pSession->GetSessionID(), cPkt); });

    return true;
}

bool Handle_CSEnterGameReq(PacketSessionRef& pSession, Protocol::CSEnterGameReq& cPkt)
{
    // TODO
    g_pZone->DoAsync([pSession, cPkt] {g_pZone->OnEnterGame(pSession->GetSessionID(), cPkt); });
    return true;
}

bool Handle_CSChatReq(PacketSessionRef& pSession, Protocol::CSChatReq& cPkt)
{
    if (pSession == nullptr || g_pLobby == nullptr)
        return false;

    if (cPkt.message().empty() || cPkt.message().size() > 512)
        return false;

    return true;
}

bool Handle_CSPingReq(PacketSessionRef& pSession, Protocol::CSPingReq& cPkt)
{
    Protocol::SCPingAck cAck;
    cAck.set_clienttick(cPkt.clienttick());
    pSession->Send(ClientPacketHandler::MakeSendBuffer(cAck));
    return true;
}

bool Handle_CSMoveReq(PacketSessionRef& pSession, Protocol::CSMoveReq& cPkt)
{
    // TODO
    //g_pZone->Move()
    return true;
}
