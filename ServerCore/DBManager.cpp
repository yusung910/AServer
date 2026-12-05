#include "pch.h"
#include "DBManager.h"
#include "ThreadManager.h"
#include "DBConnectionPool.h"   // DBConnection.h도 함께 포함됨
#include "DBTask.h"

void DBManager::Init(XmlNode cDatabaseInfo)
{
    DBConnectInfo cDBConnectInfo;

    cDBConnectInfo.m_strDriver = cDatabaseInfo.GetStringAttr(L"Driver");
    cDBConnectInfo.m_strDatabase = cDatabaseInfo.GetStringAttr(L"Database");
    cDBConnectInfo.m_strUID = cDatabaseInfo.GetStringAttr(L"UID");
    cDBConnectInfo.m_strPWD = cDatabaseInfo.GetStringAttr(L"PWD");
    cDBConnectInfo.m_strIP = cDatabaseInfo.GetStringAttr(L"IP");
    cDBConnectInfo.m_iPort = cDatabaseInfo.GetInt32Attr(L"PORT");

    m_cDBPool.Connect(cDBConnectInfo);
}

bool DBManager::Start(int32 iThreadCount)
{
    m_bIsRunning.store(true);
    for (int32 i = 0; i < iThreadCount; i++)
        m_vecQueues.push_back(MakeShared<DBTaskQueue>());

    for (int32 i = 0; i < iThreadCount; i++)
        g_pThreadManager->Launch([this, i]() {
            WorkerLoop(i);
        });

    return true;
}
void DBManager::Push(uint64 i64Key, DBTaskRef pTask)
{
    ASSERT_CRASH(m_vecQueues.empty() == false);
    m_vecQueues[i64Key % m_vecQueues.size()]->Push(pTask);
}


void DBManager::WorkerLoop(int32 iIndex)
{
    DBConnection* pConn = m_cDBPool.Pop();
    ASSERT_CRASH(pConn != nullptr);                 // 풀 크기 >= DB 스레드 수

    DBTaskQueueRef pQueue = m_vecQueues[iIndex];
    while (DBTaskRef pTask = pQueue->WaitPop())
    {
        pTask->Execute(pConn);
    }
    m_cDBPool.Push(pConn);
}

void DBManager::Stop()
{
    m_bIsRunning.store(false);
    for (DBTaskQueueRef& pQueue : m_vecQueues)
        pQueue->WakeAll();
}