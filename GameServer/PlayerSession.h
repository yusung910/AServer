#pragma once
#include "Session.h"

class PlayerSession : public PacketSession
{
public:
    ~PlayerSession()
    {

    }
    virtual void OnConnected() override;
    virtual void OnDisconnected() override;
    virtual void OnRecvPacket(BYTE* pBuffer, int32 iLen) override;
    virtual void OnSend(int32 iLen) override;

    uint64 GetDBKey()
    {
        const uint64 ui64Seq = m_i64AccountSeq.load();
        if (ui64Seq > 0)
            return ui64Seq;

        return GetSessionID();
    }

public:
    bool TryBeginLogin();
    void CompleteLogin(uint64 i64AccountSeq);
    void FailLogin();

    ESessionState GetState() { return m_eState.load(); }
    uint64 GetAccountSeq() { return m_i64AccountSeq.load(); }

    bool IsLogin();

public:
    bool TryBeginEnterGame();
    void CompleteEnterGame(uint64 i64ChampSeq);
    void FailEntergame();


private:
    void PushAccept();
    void PushPacket(BYTE* pBuffer, int32 iLen);
    void PushClose();

private:
    Atomic<ESessionState> m_eState = ESessionState::Connected;
    Atomic<uint64> m_i64AccountSeq = 0;
    Atomic<uint64> m_i64ChampSeq = 0;
};
