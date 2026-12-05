#include "pch.h"
#include "CoreGlobal.h"
#include "ThreadManager.h"
#include "DeadLockProfiler.h"
#include "SocketUtils.h"
#include "SendBuffer.h"
#include "GlobalTaskQueue.h"
#include "TaskTimer.h"
#include "DBConnectionPool.h"
#include "ConsoleLog.h"
#include "DBManager.h"

ThreadManager* g_pThreadManager = nullptr;
DeadLockProfiler* g_pDeadLockProfiler = nullptr;
MemoryManager* g_pMemoryManager = nullptr;
SendBufferManager* g_pSendBufferManager = nullptr;
GlobalTaskQueue* g_pGlobalTaskQueue = nullptr;
TaskTimer* g_pTaskTimer = nullptr;
ConsoleLog* g_pConsoleLog = nullptr;
Map<int32, DBManager*>* g_mapDBManager = nullptr;

class CoreGlobal
{
public:
    CoreGlobal()
    {
        g_pThreadManager = new ThreadManager();
        g_pDeadLockProfiler = new DeadLockProfiler();
        g_pMemoryManager = new MemoryManager();

        g_mapDBManager = new Map<int32, DBManager*>();

        g_pSendBufferManager = new SendBufferManager();
        g_pGlobalTaskQueue = new GlobalTaskQueue();
        g_pTaskTimer = new TaskTimer();
        g_pConsoleLog = new ConsoleLog();
        SocketUtils::Init();
    }


    ~CoreGlobal()
    {
        for (auto pDBManger : *g_mapDBManager)
        {
            pDBManger.second->Stop();
        }
        g_pThreadManager->Join();
        
        delete g_mapDBManager;
        delete g_pThreadManager;
        delete g_pDeadLockProfiler;
        delete g_pMemoryManager;
        delete g_pSendBufferManager;
        delete g_pGlobalTaskQueue;
        delete g_pTaskTimer;
        delete g_pConsoleLog;

        SocketUtils::Clear();
    }

} g_cCoreGlobal;


