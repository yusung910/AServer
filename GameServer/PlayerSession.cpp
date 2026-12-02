#include "pch.h"
#include "PlayerSession.h"
#include "PlayerSessionManager.h"
#include "ClientPacketHandler.h"

void PlayerSession::OnConnected()
{
    g_cSessionManager.Add(std::static_pointer_cast<PlayerSession>(shared_from_this()));
}
void PlayerSession::OnDisconnected()
{
    g_cSessionManager.Remove(std::static_pointer_cast<PlayerSession>(shared_from_this()));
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