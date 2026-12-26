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

public:
    bool TryBeginLogin();
    void CompleteLogin(int64 i64Seq);
    void FailLogin();

    ESessionState GetState() { return m_eState.load(); }
    int64 GetAccountSeq() { return m_i64AccountSeq.load(); }

private:
    Atomic<ESessionState> m_eState = ESessionState::Connected;
    Atomic<int64> m_i64AccountSeq = 0;
};
