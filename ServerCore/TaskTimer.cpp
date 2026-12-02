#include "pch.h"
#include "TaskTimer.h"
#include "TaskQueue.h"

void TaskTimer::Reserve(uint64 i64TickAfter, std::weak_ptr<TaskQueue> pcOwner, TaskRef pcTask)
{
    const uint64 i64ExecuteTick = ::GetTickCount64() + i64TickAfter;
    TaskData* pTaskData = ObjectPool<TaskData>::Pop(pcOwner, pcTask);

    WRITE_LOCK;

    m_qItems.push(TimerItem{ i64ExecuteTick, pTaskData });
}

void TaskTimer::Distribute(uint64 i64Now)
{
    if (m_bIsDistributing.exchange(true))
        return;


    Vector<TimerItem> vecItems;
    {
        WRITE_LOCK;
        while (m_qItems.empty() == false)
        {
            const TimerItem& cItem = m_qItems.top();
            if (cItem.i64ExecuteTick > i64Now)
                break;

            vecItems.push_back(cItem);
            m_qItems.pop();
        }
    }

    for (TimerItem& cItem : vecItems)
    {
        TaskData* pTaskData = cItem.pTaskData;
        if (pTaskData == nullptr)
            continue;

        TaskQueueRef pTaskQueue = pTaskData->pcOwner.lock();
        if (pTaskQueue != nullptr)
            pTaskQueue->Push(pTaskData->pcTask, true);

        ObjectPool<TaskData>::Push(pTaskData);
    }

    m_bIsDistributing.store(false);
}

void TaskTimer::Clear()
{
    WRITE_LOCK;
    while (m_qItems.empty() == false)
    {
        const TimerItem& cItem = m_qItems.top();
        ObjectPool<TaskData>::Push(cItem.pTaskData);
        m_qItems.pop();
    }
}
