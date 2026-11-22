#include "pch.h" 
#include "CorePCH.h"
#include "ThreadManager.h"
#include "Service.h"
#include "Session.h"
#include "GameSession.h"
#include "GameSessionManager.h"
#include "BufferWriter.h"
#include "ServerPacketHandler.h"
#include <tchar.h>

int main()
{
    ServerPacketHandler::Init();

    ServerServiceRef service = MakeShared<ServerService>(
        NetworkAddress(L"127.0.0.1", 7878),
        MakeShared<IOCPCore>(),
        MakeShared<GameSession>,
        100
    );

    ASSERT_CRASH(service->Start());

    for (int32 i = 0; i < 5; i++)
    {
        GThreadManager->Launch([=]() {
            while (true)
            {
                service->GetIOCPCore()->Dispatch();
                //std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            }
            });
    }

    WCHAR sendData3[1000] = L"가나다라"; //UTF-16

    while (true)
    {
        //SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(pkt);

        //GSessionManager.Broadcast(sendBuffer);

        //std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }

    GThreadManager->Join();
    return 0;
}