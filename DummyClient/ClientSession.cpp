#include "pch.h"
#include "ClientSession.h"
#include "ServerPacketHandler.h"
#include "DummyStats.h"

void ClientSession::SendRandomChat()
{
    Protocol::CSChatReq cReq;

    cReq.set_message("테스트 메세지");
    auto pSendBuffer = ServerPacketHandler::MakeSendBuffer(cReq);

    Send(pSendBuffer);
}

void ClientSession::SendPing()
{
    Protocol::CSPingReq cReq;
    cReq.set_clienttick(NowUs());
    Send(ServerPacketHandler::MakeSendBuffer(cReq));
    g_cStats.m_i64SendCount.fetch_add(1, std::memory_order_relaxed);
}

void ClientSession::SendChat()                 // 기존 SendRandomChat 대체
{
    Protocol::CSChatReq cReq;
    cReq.set_accountseq(m_i64AccountSeq);
    cReq.set_message("테스트 메세지");
    cReq.set_clienttick(NowUs());
    Send(ServerPacketHandler::MakeSendBuffer(cReq));
    g_cStats.m_i64SendCount.fetch_add(1, std::memory_order_relaxed);
}