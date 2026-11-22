#include "pch.h"
#include <iostream>
#include "Service.h"
#include "Session.h"
#include "ThreadManager.h"
#include "BufferReader.h"
#include "ClientPacketHandler.h"

class ServerSession : public PacketSession
{
public:
    ~ServerSession()
    {
        std::cout << "~ServerSession" << std::endl;;
    }

    virtual void OnConnected() override
    {
        //std::cout << "Connected Server!!" << std::endl;
    }
    virtual void OnRecvPacket(BYTE* buffer, int32 len) override
    {
        PacketSessionRef session = GetPacketSessionRef();
        PacketHeader* header = reinterpret_cast<PacketHeader*>(buffer);
        ClientPacketHandler::HandlePacket(session, buffer, len);
    }

    virtual void OnSend(int32 len) override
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
    ClientPacketHandler::Init();

    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    ClientServiceRef service = MakeShared<ClientService>(
        NetworkAddress(L"127.0.0.1", 7878),
        MakeShared<IOCPCore>(),
        MakeShared<ServerSession>,
        1
    );

    ASSERT_CRASH(service->Start());

    for (int32 i = 0; i < 2; i++)
    {
        GThreadManager->Launch([=]() {
            while (true)
            {
                service->GetIOCPCore()->Dispatch();
            }
            });
    }
    GThreadManager->Join();
    return 0;
}