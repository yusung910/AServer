#include "pch.h"
#include "DBManager.h"
#include "ThreadManager.h"
#include "DBConnectionPool.h"   // DBConnection.h도 함께 포함됨
#include "DBConnectionGuard.h"
#include "DBTask.h"
#include "DBSynchronizer.h"

void DBManager::Init(XmlNode cDatabaseInfo)
{
    DBConnectInfo cDBConnectInfo;

    cDBConnectInfo.m_strDriver = cDatabaseInfo.GetStringAttr(L"Driver");
    cDBConnectInfo.m_strDatabase = cDatabaseInfo.GetStringAttr(L"DBName");
    cDBConnectInfo.m_strUID = cDatabaseInfo.GetStringAttr(L"UID");
    cDBConnectInfo.m_strPWD = cDatabaseInfo.GetStringAttr(L"PWD");
    cDBConnectInfo.m_strIP = cDatabaseInfo.GetStringAttr(L"IP");
    cDBConnectInfo.m_iPort = cDatabaseInfo.GetInt32Attr(L"PORT");
    cDBConnectInfo.m_iDBConnectionPoolCount = cDatabaseInfo.GetInt32Attr(L"DBConnectionPoolCount");

    ASSERT_CRASH(cDBConnectInfo.m_iDBConnectionPoolCount > 0);

    ASSERT_CRASH(m_cDBPool.Connect(cDBConnectInfo));

    auto pcDBConn = m_cDBPool.Pop();
    DBSynchronizer cDBSync((*pcDBConn));
    cDBSync.Synchronize(cDatabaseInfo.GetStringAttr(L"DBSchemaFile"));
    m_cDBPool.Push(pcDBConn);
}

bool DBManager::Start(int32 iThreadCount)
{
    ASSERT_CRASH(iThreadCount > 0);
    m_bIsRunning.store(true);
    for (int32 i = 0; i < iThreadCount; i++)
        m_vecQueues.push_back(MakeShared<DBTaskQueue>());

    for (int32 i = 0; i < iThreadCount; i++)
    {
        m_vThreads.emplace_back(
            ThreadManager::CreateThread([this, i]() { 
                WorkerLoop(i);
            })
        );
    }

    return true;
}
bool DBManager::Push(uint64 i64Key, DBTaskRef pTask)
{
    ASSERT_CRASH(m_vecQueues.empty() == false);
    return m_vecQueues[i64Key % m_vecQueues.size()]->Push(pTask);
}

void DBManager::WorkerLoop(int32 iIndex)
{
    DBTaskQueueRef pQueue = m_vecQueues[iIndex];
    while (DBTaskRef pTask = pQueue->WaitPop())
    {
        DBConnectionGuard cConnGuard(m_cDBPool);
        pTask->Execute(cConnGuard.Get());
    }
}

void DBManager::Stop()
{
    if (m_bIsRunning.exchange(false) == false)
        return;

    for (DBTaskQueueRef& pQueue : m_vecQueues)
        pQueue->WakeAll();

    for (std::thread& cThread : m_vThreads)
    {
        if (cThread.joinable())
            cThread.join();
    }

    m_vThreads.clear();

}