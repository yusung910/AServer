#include "pch.h"
#include "PC.h"
#include "Lobby.h"
#include "TaskQueue.h"
#include "PlayerSession.h"

std::shared_ptr<Lobby> g_pLobby = std::make_shared<Lobby>();

void Lobby::Enter(PCRef pcPlayer)
{
    m_mapPlayers[pcPlayer->m_iPCId] = pcPlayer;
}

void Lobby::Leave(PCRef pcPlayer)
{
    m_mapPlayers.erase(pcPlayer->m_iPCId);
}

void Lobby::BroadCast(SendBufferRef pcSendBuffer)
{
    for (auto& [iPCId, pcPlayer] : m_mapPlayers)
    {
        if (pcPlayer->m_pSession != nullptr)
            pcPlayer->m_pSession->Send(pcSendBuffer);
    }
}
