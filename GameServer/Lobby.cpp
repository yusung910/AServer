#include "pch.h"
#include "PC.h"
#include "Chat.h"
#include "Lobby.h"
#include "TaskQueue.h"
#include "PlayerSession.h"
#include "ClientPacketHandler.h"
#include "ThreadManager.h"

LobbyRef g_pLobby = nullptr;

Lobby::Lobby()
{
    // CPU 논리 코어 수만큼 샤드 생성 (조회 실패 시 0 → 최소 1개)
    const uint32 iShardCount = ThreadManager::GetCoreCount();

    m_vChatShards.reserve(iShardCount);
    for (uint32 i = 0; i < iShardCount; ++i)
        m_vChatShards.push_back(MakeShared<Chat>());
}

void Lobby::Enter(PCRef pcPlayer)
{
    if (pcPlayer->m_pSession == nullptr || pcPlayer->m_pSession->IsConnected() == false)
        return;

    m_mapPlayers[pcPlayer->m_iSessionID] = pcPlayer;

    ChatRef pChat = GetChatShard(pcPlayer->m_iSessionID);
    pChat->DoAsync([pChat, pcPlayer]() { pChat->Enter(pcPlayer); });
}

void Lobby::Leave(uint64 i64SessionID)
{
    m_mapPlayers.erase(i64SessionID);

    ChatRef pChat = GetChatShard(i64SessionID);
    pChat->DoAsync([pChat, i64SessionID]() { pChat->Leave(i64SessionID); });
}

void Lobby::BroadCast(SendBufferRef pcSendBuffer)
{
    for (const ChatRef& pChat : m_vChatShards)
    {
        ChatRef pTarget = pChat;
        pTarget->DoAsync([pTarget, pcSendBuffer]() { pTarget->BroadCast(pcSendBuffer); });
    }
}

void Lobby::BroadCastChat(uint64 i64SessionID, const Protocol::CSChatReq& cPkt)
{
    auto pPCRef = Find(i64SessionID);
    if (pPCRef == nullptr)
        return;

    Protocol::SCChatAck cAck;
    cAck.set_message(cPkt.message());
    cAck.set_clienttick(cPkt.clienttick());
    auto cPlayerInfo = cAck.mutable_playerinfo();

    cPlayerInfo->set_id(pPCRef->m_iAccountId);
    cPlayerInfo->set_name(pPCRef->m_strCharacterName);
    cPlayerInfo->set_type(Protocol::PlayerType::DUMMY);

    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cAck);
    BroadCast(pSendBuffer);
}

PCRef Lobby::Find(uint64 i64SessionID)
{
    auto pPCRef = m_mapPlayers.find(i64SessionID);
    if (pPCRef != m_mapPlayers.end())
        return pPCRef->second;
    
    return nullptr;
}

ChatRef Lobby::GetChatShard(uint64 i64SessionID)
{
    // 같은 플레이어는 항상 같은 샤드 → 수신 순서 보장
    return m_vChatShards[i64SessionID % m_vChatShards.size()];
}
