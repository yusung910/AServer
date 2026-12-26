#pragma once
class PlayerSession;

class PlayerSessionManager
{
public:
    void Add(PlayerSessionRef pSession);
    void Remove(PlayerSessionRef pSession);
    void Remove(uint64 i64SessionID);
    PlayerSessionRef Find(uint64 i64SessionID);
    void Broadcast(SendBufferRef pSendBuffer);

    void Send(uint64 i64SessionID, SendBufferRef pSendBuffer);
private:
    USE_LOCK;
    Map<uint64, PlayerSessionRef> m_mapAccount;
};

extern PlayerSessionManagerRef g_pSessionManager;