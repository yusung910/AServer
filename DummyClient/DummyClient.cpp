#include "pch.h"
#include <iostream>
#include "Service.h"
#include "Session.h"
#include "ThreadManager.h"
#include "BufferReader.h"
#include "ServerPacketHandler.h"

class ServerSession : public PacketSession
{
public:
    ~ServerSession()
    {
        std::cout << "~ServerSession" << std::endl;;
    }

    virtual void OnConnected() override
    {
        Protocol::CSLoginReq cPkt;
        auto pSendBuffer = ServerPacketHandler::MakeSendBuffer(cPkt);
        Send(pSendBuffer);
        //std::cout << "Connected Server!!" << std::endl;
    }
    virtual void OnRecvPacket(BYTE* pBuffer, int32 iLen) override
    {
        PacketSessionRef pSession = GetPacketSessionRef();
        PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
        ServerPacketHandler::HandlePacket(pSession, pBuffer, iLen);
    }

    virtual void OnSend(int32 iLen) override
    {
        //std::cout << "OnSend Length = " << len << std::endl;
    }

    virtual void OnDisconnected() override
    {
        //std::cout << "On Disconnected!!" << std::endl;
    }
};

int main()
{
    ServerPacketHandler::Init();

    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    ClientServiceRef pService = MakeShared<ClientService>(
        NetworkAddress(L"192.168.40.75", 7878),
        MakeShared<IOCPCore>(),
        MakeShared<ServerSession>,
        1
    );

    ASSERT_CRASH(pService->Start());

    for (int32 i = 0; i < 2; i++)
    {
        g_pThreadManager->Launch([=]() {
            while (true)
            {
                pService->GetIOCPCore()->Dispatch();
            }
            });
    }

    g_pThreadManager->Join();
    return 0;
}