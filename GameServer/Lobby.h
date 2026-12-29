#pragma once
#include "TaskQueue.h"

class Lobby : public TaskQueue
{
public:
    Lobby();
    void RequestChampionList(const PlayerSessionRef& pSession);
    void RequestChampionCreate(uint64 i64SessionID, Protocol::CSCreateChampionReq cPkt);
    void RequestEnterGame(const PlayerSessionRef& pPlayerSession, Protocol::CSEnterGameReq cPkt);

private:
    void SendChampionList(bool bIsSuccess, const PlayerSessionRef& pSession, FGetChampionList& cParam, Vector<FGetChampionList>& cRows);
    void SendCreatedChampionInfo(bool bIsSuccess, const PlayerSessionRef& pSession, FInsertChampion& cParam, FInsertChampion* cRow);
    void OnGetChampInfo(bool bIsSuccess, const PlayerSessionRef& pSession, FGetChampionInfo& cParam, FGetChampionInfo* cRow);
};

extern LobbyRef g_pLobby;

