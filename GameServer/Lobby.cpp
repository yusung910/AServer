#include "pch.h"
#include "PC.h"
#include "Lobby.h"
#include "Zone.h"
#include "TaskQueue.h"
#include "PlayerSession.h"
#include "ClientPacketHandler.h"
#include "ThreadManager.h"

LobbyRef g_pLobby = nullptr;

Lobby::Lobby()
{
}

void Lobby::Enter(PCRef pcPlayer)
{
    if (pcPlayer->m_pSession == nullptr || pcPlayer->m_pSession->IsConnected() == false)
        return;

    m_mapPlayers[pcPlayer->m_iSessionID] = pcPlayer;
    //to do 캐릭터 목록, 캐릭터 목록 조회
}

void Lobby::Leave(uint64 i64SessionID)
{
    auto pcPlayer = Find(i64SessionID);
    if (nullptr == pcPlayer)
        return;

    m_mapPlayers.erase(i64SessionID);
}

PCRef Lobby::Find(uint64 i64SessionID)
{
    auto pPCRef = m_mapPlayers.find(i64SessionID);
    if (pPCRef != m_mapPlayers.end())
        return pPCRef->second;
    
    return nullptr;
}