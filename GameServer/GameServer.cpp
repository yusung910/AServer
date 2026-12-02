#include "pch.h" 
#include "CorePCH.h"
#include "ThreadManager.h"
#include "Service.h"
#include "Session.h"
#include "PlayerSession.h"
#include "PlayerSessionManager.h"
#include "BufferWriter.h"
#include "ClientPacketHandler.h"
#include <tchar.h>
#include "Protocol.pb.h"
#include "Task.h"
#include "TaskQueue.h"
#include "Lobby.h"
enum
{
    WORKER_TICK = 64
};

void DoWorkerTask(ServerServiceRef& pService)
{
    while (true)
    {
        l_i64EndTickCount = ::GetTickCount64();
        pService->GetIOCPCore()->Dispatch();

        ThreadManager::DistributeReservedTasks();

        ThreadManager::DoGlobalTaskQueue();
    }
}

int main()
{
    ClientPacketHandler::Init();

    ServerServiceRef pService = MakeShared<ServerService>(
        NetworkAddress(L"127.0.0.1", 7878),
        MakeShared<IOCPCore>(),
        MakeShared<PlayerSession>,
        100
    );

    ASSERT_CRASH(pService->Start());

    for (int i = 0; i < 5; i++)
    {
        g_pThreadManager->Launch([&pService]() {
            while (true)
            {
                DoWorkerTask(pService);
            }
        });
    }

    g_pThreadManager->Join();
    return 0;
}