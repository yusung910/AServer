#pragma once
#include "Session.h"

class PlayerSession : public PacketSession
{
public:
    ~PlayerSession()
    {
        std::cout << "~PlayerSession" << std::endl;;
    }
    virtual void OnConnected() override;
    virtual void OnDisconnected() override;
    virtual void OnRecvPacket(BYTE* pBuffer, int32 iLen) override;
    virtual void OnSend(int32 iLen) override;

private:
};
