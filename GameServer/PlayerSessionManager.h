#pragma once
class PlayerSession;

using PlayerSessionRef = std::shared_ptr<PlayerSession>;
class PlayerSessionManager
{
public:
    void Add(PlayerSessionRef pSession);
    void Remove(PlayerSessionRef pSession);
    void Broadcast(SendBufferRef pSendBuffer);
private:
    USE_LOCK;
    Set<PlayerSessionRef> m_setSessions;
};


extern PlayerSessionManager g_cSessionManager;