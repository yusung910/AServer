#include "pch.h"
#include "PlayerSession.h"
#include "SessionData.h"

#include "PlayerSessionManager.h"
#include "ClientPacketHandler.h"
#include "Lobby.h"
#include "Login.h"
#include "Zone.h"

void PlayerSession::OnConnected()
{
    PushAccept();
}

void PlayerSession::OnDisconnected()
{
    PushClose();
}

void PlayerSession::OnRecvPacket(BYTE* pBuffer, int32 iLen)
{
    PushPacket(pBuffer, iLen);
}

void PlayerSession::OnSend(int32 iLen)
{
    
}

bool PlayerSession::TryBeginLogin()
{
    ESessionState m_eExpected = ESessionState::Connected;
    return m_eState.compare_exchange_strong(m_eExpected, ESessionState::LoggingIn);
}

void PlayerSession::CompleteLogin(uint64 i64AccountSeq)
{
    m_i64AccountSeq.store(i64AccountSeq);
    m_eState.store(ESessionState::Authenticated);
}

void PlayerSession::FailLogin()
{
    m_eState.store(ESessionState::Connected);
}

bool PlayerSession::IsLogin()
{
    return (ESessionState::Authenticated == m_eState.load());
}

bool PlayerSession::TryBeginEnterGame()
{
    ESessionState m_eExpected = ESessionState::Authenticated;
    return m_eState.compare_exchange_strong(m_eExpected, ESessionState::EnteringGame);
}

void PlayerSession::CompleteEnterGame(uint64 i64ChampSeq)
{
    m_i64ChampSeq.store(i64ChampSeq);
    m_eState.store(ESessionState::InGame);
}

void PlayerSession::FailEntergame()
{
    m_eState.store(ESessionState::Authenticated);
}

void PlayerSession::PushAccept()
{
    SessionDataRef pData = MakeShared<SessionData>();
    pData->eType = ESessionData::Accept;
    pData->pSession = std::static_pointer_cast<PlayerSession>(shared_from_this());
    g_pSessionDataQueue->Push(pData);
}

void PlayerSession::PushPacket(BYTE * pBuffer, int32 iLen)
{
    SessionDataRef pData = MakeShared<SessionData>();
    pData->eType = ESessionData::Packet;
    pData->pSession = std::static_pointer_cast<PlayerSession>(shared_from_this());
    pData->vecPacket.assign(pBuffer, pBuffer + iLen);
    g_pSessionDataQueue->Push(pData);
}


void PlayerSession::PushClose()
{
    SessionDataRef pData = MakeShared<SessionData>();
    pData->eType = ESessionData::Close;
    pData->pSession = std::static_pointer_cast<PlayerSession>(shared_from_this());
    g_pSessionDataQueue->Push(pData);
}
