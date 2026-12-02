#pragma once
class GlobalTaskQueue
{
public:
    GlobalTaskQueue();
    ~GlobalTaskQueue();

    void Push(TaskQueueRef pTaskQueue);
    TaskQueueRef Pop();

private:
    LockQueue<TaskQueueRef> m_TaskQueue;
};

