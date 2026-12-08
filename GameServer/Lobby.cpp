#include "pch.h"
#include "PC.h"
#include "Lobby.h"
#include "TaskQueue.h"
#include "PlayerSession.h"
#include "ClientPacketHandler.h"

LobbyRef g_pLobby = nullptr;

void Lobby::Enter(PCRef pcPlayer)
{
    if (pcPlayer->m_pSession == nullptr || pcPlayer->m_pSession->IsConnected() == false)
        return;

    m_mapPlayers[pcPlayer->m_iSessionID] = pcPlayer;
}

void Lobby::Leave(uint64 i64SessionID)
{
    m_mapPlayers.erase(i64SessionID);
}

void Lobby::BroadCast(SendBufferRef pcSendBuffer)
{
    for (auto& [iPCId, pcPlayer] : m_mapPlayers)
    {
        if (pcPlayer->m_pSession != nullptr)
            pcPlayer->m_pSession->Send(pcSendBuffer);
    }
}

void Lobby::BroadCastChat(uint64 i64SessionID, const Protocol::CSChatReq& cPkt)
{
    auto pPCRef = Find(i64SessionID);
    if (pPCRef == nullptr)
        return;

    Protocol::SCChatAck cAck;
    cAck.set_message(cPkt.message());
    auto cPlayerInfo = cAck.mutable_playerinfo();

    cPlayerInfo->set_id(pPCRef->m_iAccountId);
    cPlayerInfo->set_name(pPCRef->m_strCharacterName);
    cPlayerInfo->set_type(Protocol::PlayerType::DUMMY);

    std::cout << "[ " << pPCRef->m_strCharacterName << " ] : " << cPkt.message() << std::endl;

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
