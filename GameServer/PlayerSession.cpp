#include "pch.h"
#include "PlayerSession.h"
#include "PlayerSessionManager.h"
#include "ClientPacketHandler.h"
#include "Lobby.h"
#include "Login.h"

void PlayerSession::OnConnected()
{
    g_pSessionManager->Add(std::static_pointer_cast<PlayerSession>(shared_from_this()));
}
void PlayerSession::OnDisconnected()
{
    g_pSessionManager->Remove(std::static_pointer_cast<PlayerSession>(shared_from_this()));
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

bool PlayerSession::TryBeginLogin()
{
    ESessionState m_eExpected = ESessionState::Connected;
    return m_eState.compare_exchange_strong(m_eExpected, ESessionState::LoggingIn);
}

void PlayerSession::CompleteLogin(int64 i64Seq)
{
    m_i64AccountSeq.store(i64Seq);
    m_eState.store(ESessionState::Authenticated);
}

void PlayerSession::FailLogin()
{
    m_eState.store(ESessionState::Connected);
}
