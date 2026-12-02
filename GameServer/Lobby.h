#pragma once
#include "TaskQueue.h"

class Lobby : public TaskQueue
{
public:
    void Enter(PCRef pcPlayer);
    void Leave(PCRef pcPlayer);
    void BroadCast(SendBufferRef pcSendBuffer);

private:
    std::map<uint64, PCRef> m_mapPlayers;
};

extern std::shared_ptr<Lobby> g_pLobby;

