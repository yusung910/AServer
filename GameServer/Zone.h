#pragma once
#include "TaskQueue.h"
#include "PC.h"
#include "PlayerSession.h"

class Zone : public TaskQueue
{
public:
    void OnEnterGame(PCRef pcChampion);
    void Leave(uint64 i64SessionID);
    void Move(PCRef pcChampion);
    void Broadcast(SendBufferRef pcSendBuffer);

private:
    void FillChampionInfo(const Common::ChampionData& cData, Protocol::ChampionInfo* pcInfo);
    void SendEnterGameAck(const PCRef& pcChamp);
    PCRef FindPCBySessionID(uint64 i64SessionID);
private:
    //<SessionID, PCRef>
    std::unordered_map<uint64, PCRef> m_mapPlayers;
};

extern ZoneRef g_pZone;