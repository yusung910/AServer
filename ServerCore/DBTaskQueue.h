#pragma once

class DBTaskQueue
{
public:
    bool Push(DBTaskRef pcDBTask);
    DBTaskRef WaitPop();     // 비었으면 잠들었다가, Task가 들어오거나 Wake 되면 깨어남
    void WakeAll();          // 종료 시 잠든 스레드 깨우기
private:
    Mutex m_cMutex;
    CondVar m_cCondVar;
    Queue<DBTaskRef> m_qTasks;
    Atomic<bool> m_bIsWake = false;  // m_cMutex로 보호
    
};

