#include "pch.h"
#include "ServerPacketHandler.h"
#include "ClientSession.h"
#include "DummyStats.h"

PacketHandlerFunc g_arrPacketHandler[UINT16_MAX + 1];

bool INVALID(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
{
    PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
    // TODO : Log
    return false;
}

bool Handle_SCHostHelloAck(PacketSessionRef& pSession, Protocol::SCHostHelloAck& cPkt)
{
    // TODO
    return true;
}

bool Handle_SCLoginAck(PacketSessionRef& pSession, Protocol::SCLoginAck& cPkt)
{
    if (cPkt.issuccess() == false)
        return false;
    

    if (cPkt.issuccess())
    {
        auto pClientSession = std::static_pointer_cast<ClientSession>(pSession);
        pClientSession->m_i64AccountSeq = cPkt.accountinfo().accountseq();
        if (pClientSession->m_bEntered.exchange(true) == false)     // 그다음 Entered (중복 카운트 방지)
            g_cStats.m_iLoggedIn.fetch_add(1, std::memory_order_relaxed);
    }

    return true;
}

bool Handle_SCEnterGameAck(PacketSessionRef& pSession, Protocol::SCEnterGameAck& cPkt)
{
    // TODO
    return true;
}

bool Handle_SCChatAck(PacketSessionRef& pSession, Protocol::SCChatAck& cPkt)
{
    const uint64 i64NowUs = NowUs();
    g_cStats.m_i64RecvCount.fetch_add(1, std::memory_order_relaxed);

    // 브로드캐스트라 남의 채팅도 받음 → RTT는 "내가 보낸 채팅이 나한테 돌아온 것"만 측정
    //auto pClientSession = std::static_pointer_cast<ClientSession>(pSession);
    //if (cPkt.accountinfo() != pClientSession->m_i64AccountSeq)
    //    return true;

    //const uint64 i64SentUs = cPkt.clienttick();
    //if (i64SentUs != 0 && i64SentUs <= i64NowUs)
    //    g_cStats.AddRtt(i64NowUs - i64SentUs);
    
    return true;
}

bool Handle_SCPingAck(PacketSessionRef& pSession, Protocol::SCPingAck& cPkt)
{
    // TODO
    const uint64 i64NowUs = NowUs();
    const uint64 i64SentUs = cPkt.clienttick();

    // std::memory_order_relaxed는 C++ std::atomic 연산에서 원자성(atomicity)과
    // 해당 단일 원자 변수의 수정 순서 일관성(modification order consistency)만 보장하고,
    // 주변 메모리 접근에 대한 스레드 간 동기화나
    // 명령어 재배치 제한은 전혀 걸지 않는 가장 약한 메모리 순서 옵션입니다.
    g_cStats.m_i64RecvCount.fetch_add(1, std::memory_order_relaxed);

    if (i64SentUs == 0 || i64SentUs > i64NowUs)
        return true;

    g_cStats.AddRtt(i64NowUs - i64SentUs);

    return true;
}

bool Handle_SCMoveNtf(PacketSessionRef& pSession, Protocol::SCMoveNtf& cPkt)
{
    // TODO
    return true;
}

bool Handle_SCSpawnNtf(PacketSessionRef& pSession, Protocol::SCSpawnNtf& cPkt)
{
    // TODO
    return true;
}

bool Handle_SCDespawnNtf(PacketSessionRef& pSession, Protocol::SCDespawnNtf& cPkt)
{
    // TODO
    return true;
}

bool Handle_SCCreateChampionAck(PacketSessionRef& pSession, Protocol::SCCreateChampionAck& cPkt)
{
    // TODO
    return true;
}
