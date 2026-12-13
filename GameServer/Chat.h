#pragma once
#include "TaskQueue.h"
#include "PC.h"
#include "PlayerSession.h"

class Chat : public TaskQueue
{
public:
    void Enter(PCRef pcPlayer) { m_mapPlayers[pcPlayer->m_iSessionID] = pcPlayer; }
    void Leave(uint64 i64SessionID) { m_mapPlayers.erase(i64SessionID); }

    void BroadCast(SendBufferRef pSendBuffer)
    {
        for (auto& [i64SessionID, pcPlayer] : m_mapPlayers)
        {
            if (pcPlayer->m_pSession != nullptr)
                pcPlayer->m_pSession->Send(pSendBuffer);
        }
    }

private:
    std::map<uint64, PCRef> m_mapPlayers;
};

