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
#include "DBConnectionPool.h"
#include "DBSynchronizer.h"
#include "DBManager.h"
#include "XmlParser.h"
enum
{
    WORKER_TICK = 64
};

void DoWorkerTask(ServerServiceRef& pService)
{
    while (true)
    {
        l_i64EndTickCount = ::GetTickCount64() + WORKER_TICK;
        pService->GetIOCPCore()->Dispatch(10);

        ThreadManager::DistributeReservedTasks();

        ThreadManager::DoGlobalTaskQueue();
    }
}

int main()
{

    //ASSERT_CRASH(g_pDBConnectionPool->Connect(10, L"Driver={ODBC Driver 17 for SQL Server};Server=192.168.45.70,14350;Database=Account;UID=pgdba;PWD=ys137985246!"));

    XmlNode cRoot;
    XmlParser cParser;
    ASSERT_CRASH(cParser.ParseFromFile(L"", OUT cRoot));

    Vector<XmlNode> vDatabases = cRoot.FindChildren(L"Database");
    for (XmlNode cDBNode : vDatabases)
    {
        int32 m_DBID = cDBNode.GetInt32Attr(L"ID");
        
        g_mapDBManager[m_DBID]->init(cDBNode);
    }

    //ASSERT_CRASH(g_pDBManager->Start(5));
    //

    ClientPacketHandler::Init();

    ServerServiceRef pService = MakeShared<ServerService>(
        NetworkAddress(L"0.0.0.0", 7878),
        MakeShared<IOCPCore>(),
        MakeShared<PlayerSession>,
        100
    );

    ASSERT_CRASH(pService->Start());

    for (int i = 0; i < 5; i++)
    {
        g_pThreadManager->Launch([&pService]() {
            DoWorkerTask(pService);
        });
    }

    g_pThreadManager->Join();
    return 0;
}