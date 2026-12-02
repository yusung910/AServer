#include "pch.h"
#include "ClientPacketHandler.h"
#include "PlayerSession.h"
#include "PC.h"

PacketHandlerFunc g_arrPacketHandler[UINT16_MAX];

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

    // TODO
    PlayerSessionRef pPlayerSession = std::static_pointer_cast<PlayerSession>(pSession);
    if (nullptr == pPlayerSession)
        return false;
    Protocol::SCLoginAck cLoginAck;
    cLoginAck.set_issuccess(true);

    static Atomic<uint64> i64PCId = 1;
    {
        auto pPC = cLoginAck.add_playerinfo();
        pPC->set_name("Hezek");
        
        PCRef pPlayerRef = MakeShared<PC>();
        pPlayerRef->m_iPCId = i64PCId++;
        pPlayerRef->m_strCharacterName = pPC->name();
        pPlayerRef->m_pSession = pPlayerSession;

        pPlayerSession->AddPC(pPlayerRef);
    }

    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cLoginAck);

    pPlayerSession->Send(pSendBuffer);

    return true;
}

bool Handle_CSEnterGameReq(PacketSessionRef& pSession, Protocol::CSEnterGameReq& cPkt)
{
    // TODO
    return true;
}

bool Handle_CSChatReq(PacketSessionRef& pSession, Protocol::CSChatReq& cPkt)
{
    return true;
}
