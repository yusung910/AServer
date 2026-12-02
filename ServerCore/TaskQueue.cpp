#include "pch.h"
#include "TaskQueue.h"
#include "GlobalTaskQueue.h"

void TaskQueue::Push(TaskRef pcTask, bool bIsPushOnly)
{
    const int32 iPrevCount = m_iTaskCount.fetch_add(1);
    m_TaskQueue.Push(pcTask);

    if (iPrevCount == 0)
    {
        if (l_pCurrentTaskQueue == nullptr && bIsPushOnly == false)
        {
            Execute();
        }
        else
        {
            g_pGlobalTaskQueue->Push(shared_from_this());
        }
    }
    
}

void TaskQueue::Execute()
{
    l_pCurrentTaskQueue = this;
    while (true)
    {
        Vector<TaskRef> vecTasks;
        m_TaskQueue.PopAll(OUT vecTasks);
        const int32 iTaskCount = static_cast<int32>(vecTasks.size());
        for (size_t i = 0; i < iTaskCount; i++)
            vecTasks[i]->Execute();

        if (m_iTaskCount.fetch_sub(iTaskCount) == iTaskCount)
        {
            l_pCurrentTaskQueue = nullptr;
            return;
        }

        const uint64 i64Now = ::GetTickCount64();
        if (i64Now >= l_i64EndTickCount)
        {
            l_pCurrentTaskQueue = nullptr;
            //여유 있는 다른 쓰레드가 실행하도록 GlobalTaskQueue에 Push
            g_pGlobalTaskQueue->Push(shared_from_this());
            return;
        }
    }
}
