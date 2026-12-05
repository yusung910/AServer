#pragma once
#include "DBTaskQueue.h"
#include "XmlParser.h"

enum class DBType : int32
{
    Account,
    Game,
    Log,
    MAX
};
class DBManager
{
public:
    void Init(XmlNode cDatabaseInfo);
    bool Start(int32 iThreadCount);
    void Push(uint64 i64Key, DBTaskRef pTask);
    void Stop();

private:
    void WorkerLoop(int32 iIndex);

private:
    Vector<DBTaskQueueRef> m_vecQueues;
    Atomic<bool> m_bIsRunning = false;
    DBConnectionPool m_cDBPool;
};