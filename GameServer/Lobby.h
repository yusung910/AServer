#pragma once
#include "TaskQueue.h"

class Lobby : public TaskQueue
{
public:
    Lobby();
    void RequestChampionList(uint64 i64SessionID);
    void RequestChampionCreate(uint64 i64SessionID, Protocol::CSCreateChampionReq cPkt);

private:
    void SendChampionList(bool bIsSuccess, Vector<DBRow<SP::GetChampions>>& cRows, uint64 i64SessionID, uint64 i64AccountSeq);
    void SendCreatedChampionInfo(bool bIsSuccess, DBRow<SP::InsertChampion>& cRows, uint64 i64SessionID);
};

extern LobbyRef g_pLobby;

