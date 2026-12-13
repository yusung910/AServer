#include "pch.h"
#include "PlayerSession.h"
#include "PlayerSessionManager.h"
#include "ClientPacketHandler.h"
#include "Lobby.h"

void PlayerSession::OnConnected()
{
    g_pSessionManager->Add(std::static_pointer_cast<PlayerSession>(shared_from_this()));
}
void PlayerSession::OnDisconnected()
{
    g_pSessionManager->Remove(std::static_pointer_cast<PlayerSession>(shared_from_this()));
    // PlayerSession::OnDisconnected
    if (LobbyRef pLobby = g_pLobby)
    {
        const uint64 i64SessionID = GetSessionID();
        pLobby->DoAsync([pLobby, i64SessionID]() { pLobby->Leave(i64SessionID); });
    }
}

void PlayerSession::OnRecvPacket(BYTE* pBuffer, int32 iLen)
{
    PacketSessionRef pSession = GetPacketSessionRef();
    PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);

    ClientPacketHandler::HandlePacket(pSession, pBuffer, iLen);
}

void PlayerSession::OnSend(int32 iLen)
{
    
}