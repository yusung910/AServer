#pragma once
#include "TaskQueue.h"

class Lobby : public TaskQueue
{
public:
    Lobby();
    void Enter(PCRef pcPlayer);
    void Leave(uint64 i64SessionID);
    void BroadCastChat(uint64 i64SessionID, const Protocol::CSChatReq& cPkt);

private:
    void BroadCast(SendBufferRef pcSendBuffer);
    PCRef Find(uint64 i64SessionID);
    ChatRef GetChatShard(uint64 i64SessionID);

private:
    std::map<uint64, PCRef> m_mapPlayers;
    Vector<ChatRef> m_vChatShards;

};

extern LobbyRef g_pLobby;

