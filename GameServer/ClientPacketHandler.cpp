#include "pch.h"
#include "ClientPacketHandler.h"
#include "PlayerSession.h"
#include "PlayerSessionManager.h"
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

    auto pcPlayerSession = g_pSessionManager->Find(pSession->GetSessionID());
    if (pcPlayerSession == nullptr)
        return false;

    g_pLogin->DoAsync([pcPlayerSession, cPkt]() { g_pLogin->OnCSLoginReq(pcPlayerSession, cPkt); });

    return true;
}

bool Handle_CSEnterGameReq(PacketSessionRef& pSession, Protocol::CSEnterGameReq& cPkt)
{
    if (pSession == nullptr)
        return false;

    auto pcPlayerSession = g_pSessionManager->Find(pSession->GetSessionID());
    if (pcPlayerSession == nullptr)
        return false;
    // TODO
    g_pLobby->DoAsync([pcPlayerSession, cPkt] {
        g_pLobby->RequestEnterGame(pcPlayerSession, cPkt);
    });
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

    return true;
}

bool Handle_CSCreateChampionReq(PacketSessionRef& pSession, Protocol::CSCreateChampionReq& cPkt)
{
    // TODO
    if (pSession == nullptr)
        return false;

    const uint64 i64SessionID = pSession->GetSessionID();
    g_pLobby->DoAsync([i64SessionID, cPkt]() { g_pLobby->RequestChampionCreate(i64SessionID, cPkt); });
    return true;
}
