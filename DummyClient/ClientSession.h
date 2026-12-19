#pragma once
#include "pch.h"
#include "ServerPacketHandler.h"
#include "DummyStats.h"

USING_SHARED_PTR(ClientSession);

class ClientSession : public PacketSession
{
public:
    ~ClientSession()
    {
    }

    virtual void OnConnected() override
    {
        g_cStats.m_iConnected.fetch_add(1, std::memory_order_relaxed);

        Protocol::CSLoginReq cPkt;
        cPkt.set_accountstr("DUMMY_" + std::to_string(GetSessionID()));
        auto pSendBuffer = ServerPacketHandler::MakeSendBuffer(cPkt);
        Send(pSendBuffer);
    }
    virtual void OnRecvPacket(BYTE* pBuffer, int32 iLen) override
    {
        PacketSessionRef pSession = GetPacketSessionRef();
        ServerPacketHandler::HandlePacket(pSession, pBuffer, iLen);
    }

    virtual void OnSend(int32 iLen) override
    {
    }

    virtual void OnDisconnected() override
    {
        g_cStats.m_iConnected.fetch_sub(1, std::memory_order_relaxed);
        if (m_bEntered.exchange(false))                       // 로그인했던 세션만 Login 수 감소
            g_cStats.m_iLoggedIn.fetch_sub(1, std::memory_order_relaxed);
    }

    virtual void OnConnectFailed(int32 iErrorCode) override
    {
        g_cStats.m_iConnectFailed.fetch_add(1, std::memory_order_relaxed);
        //굳이..?
        //if (iErrorCode == ERROR_CONNECTION_REFUSED) g_cStats.m_iConnectRefused.fetch_add(1, std::memory_order_relaxed);
        //else if (iErrorCode == ERROR_SEM_TIMEOUT)   g_cStats.m_iConnectTimeout.fetch_add(1, std::memory_order_relaxed);
    }
public:
    Atomic<bool> m_bEntered;
    uint64 m_i64AccountSeq = 0;

public:
    void SendRandomChat();
    void SendPing();
    void SendChat();
};