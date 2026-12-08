#include "pch.h"
#include "DBTaskQueue.h"
#include "DBTask.h"

bool DBTaskQueue::Push(DBTaskRef pcDBTask)
{
    {
        LockGuard cGuard(m_cMutex);
        if (m_bIsWake)
            return false;
        m_qTasks.push(pcDBTask);
    }
    m_cCondVar.notify_one();     // 락 밖에서 notify → 깨어난 스레드가 바로 락을 잡을 수 있음

    return true;
}


DBTaskRef DBTaskQueue::WaitPop()
{
    UniqueLock cLock(m_cMutex);
    m_cCondVar.wait(cLock, [this]() {
        return m_qTasks.empty() == false || m_bIsWake;   // 가짜 깨어남(spurious wakeup) 방지
    });

    if (m_qTasks.empty())        // WakeAll로 깨어난 경우
        return nullptr;

    DBTaskRef pcDBTask = m_qTasks.front();
    m_qTasks.pop();
    return pcDBTask;
}

void DBTaskQueue::WakeAll()
{
    {
        LockGuard cGuard(m_cMutex);
        m_bIsWake = true;
    }
    m_cCondVar.notify_all();
}
