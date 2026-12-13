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
#include "CrashDump.h"

ThreadManager* g_pThreadManager = nullptr;
DeadLockProfiler* g_pDeadLockProfiler = nullptr;
MemoryManager* g_pMemoryManager = nullptr;
SendBufferManager* g_pSendBufferManager = nullptr;
GlobalTaskQueue* g_pGlobalTaskQueue = nullptr;
TaskTimer* g_pTaskTimer = nullptr;
ConsoleLog* g_pConsoleLog = nullptr;
Map<int32, DBManager*>* g_mapDBManager = nullptr;

DBManager* GetDBManager(DBType eType)
{
    auto it = g_mapDBManager->find(static_cast<int32>(eType));
    if (it == g_mapDBManager->end())
        return nullptr;
    return it->second;
}

bool PushDBTask(DBType eType, uint64 i64Key, DBTaskRef pTask)
{
    DBManager* pDBManager = GetDBManager(eType);
    if (pDBManager == nullptr)
        return false;                       // 설정에 없는 DB
    return pDBManager->Push(i64Key, pTask); // 종료 중이면 false
}

template<typename T>
static void DeleteGlobal(T*& pGlobal)
{
    T* pTemp = pGlobal;
    pGlobal = nullptr;
    delete pTemp;
}

class CoreGlobal
{
public:
    CoreGlobal()
    {
        CrashDump::Install();   //가장 먼저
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
        // 이미 해제된 메모리에 접근을 막기 위함
        DeleteGlobal(g_pDeadLockProfiler);

        DeleteGlobal(g_pThreadManager);

        for (auto& [id, pDBManager] : *g_mapDBManager)
            DeleteGlobal(pDBManager);
        DeleteGlobal(g_mapDBManager);

        DeleteGlobal(g_pSendBufferManager);
        DeleteGlobal(g_pGlobalTaskQueue);

        g_pTaskTimer->Clear();
        DeleteGlobal(g_pTaskTimer);

        DeleteGlobal(g_pConsoleLog);

        DeleteGlobal(g_pMemoryManager);
        SocketUtils::Clear();
    }

} g_cCoreGlobal;

