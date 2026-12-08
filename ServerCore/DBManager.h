#pragma once
#include "DBTaskQueue.h"
#include "XmlParser.h"

class DBManager
{
public:
    ~DBManager() { Stop(); }
    void Init(XmlNode cDatabaseInfo);
    bool Start(int32 iThreadCount);
    bool Push(uint64 i64Key, DBTaskRef pTask);
    void Stop();

private:
    void WorkerLoop(int32 iIndex);

private:

    Vector<std::thread> m_vThreads;
    Vector<DBTaskQueueRef> m_vecQueues;
    Atomic<bool> m_bIsRunning = false;
    DBConnectionPool m_cDBPool;
};

