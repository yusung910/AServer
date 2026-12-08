#pragma once
#include "pch.h"
#include "ServerPacketHandler.h"

class ClientSession : public PacketSession
{
public:
    ~ClientSession()
    {
        std::cout << "~ServerSession" << std::endl;;
    }

    virtual void OnConnected() override
    {
        Protocol::CSLoginReq cPkt;
        cPkt.set_account("DUMMY_" + std::to_string(GetSessionID()));
        auto pSendBuffer = ServerPacketHandler::MakeSendBuffer(cPkt);
        Send(pSendBuffer);
        std::cout << "Connected Server!!" << std::endl;
    }
    virtual void OnRecvPacket(BYTE* pBuffer, int32 iLen) override
    {
        PacketSessionRef pSession = GetPacketSessionRef();
        PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
        ServerPacketHandler::HandlePacket(pSession, pBuffer, iLen);
    }

    virtual void OnSend(int32 iLen) override
    {
        ///std::cout << "OnSend Length = " << len << std::endl;
    }

    virtual void OnDisconnected() override
    {
        //std::cout << "On Disconnected!!" << std::endl;
    }

public:
    Atomic<bool> m_bEntered;
    uint64 m_i64AccountSeq;
public:
    void SendRandomChat();
};