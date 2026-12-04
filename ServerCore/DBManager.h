#pragma once
#include "DBTaskQueue.h"

class DBManager
{
public:
    bool Start(int32 iThreadCount);
    void Push(uint64 i64Key, DBTaskRef pTask);
    void Stop();

private:
    void WorkerLoop(int32 iIndex);
private:
    Vector<DBTaskQueueRef> m_vecQueues;
    Atomic<bool> m_bIsRunning = false;
};

