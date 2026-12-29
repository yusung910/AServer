#pragma once
#include "TaskQueue.h"
#include "PC.h"
#include "PlayerSession.h"

class Zone : public TaskQueue
{
public:
    void OnEnterGame(PCRef pcChampion);
    void Leave(PCRef pcChampion);
    void Move(PCRef pcChampion);
    void Broadcast(SendBufferRef pcSendBuffer);
private:
    //<AccountSeq, PCRef*>
    std::unordered_map<uint64, PCRef> m_mapPlayers;
};

extern ZoneRef g_pZone;