#include "pch.h"
#include "GlobalTaskQueue.h"

GlobalTaskQueue::GlobalTaskQueue()
{}

GlobalTaskQueue::~GlobalTaskQueue()
{}

void GlobalTaskQueue::Push(TaskQueueRef pTaskQueue)
{
    m_TaskQueue.Push(pTaskQueue);
}

TaskQueueRef GlobalTaskQueue::Pop()
{
    return m_TaskQueue.Pop();
}
