#pragma once

struct TaskData
{
    TaskData(std::weak_ptr<TaskQueue> pcOwner, TaskRef pcTask) : pcOwner(pcOwner), pcTask(pcTask)
    {

    }

    std::weak_ptr<TaskQueue> pcOwner;
    TaskRef pcTask;
};

struct TimerItem
{
    bool operator<(const TimerItem& cOther) const
    {
        return i64ExecuteTick > cOther.i64ExecuteTick;
    }

    uint64 i64ExecuteTick = 0;
    TaskData* pTaskData = nullptr;
};

class TaskTimer
{
public:
    void Reserve(uint64 i64TickAfter, std::weak_ptr<TaskQueue> pcOwner, TaskRef pcTask);
    void Distribute(uint64 i64Now);
    void Clear();

private:
    USE_LOCK;
    PriorityQueue<TimerItem> m_qItems;
    Atomic<bool> m_bIsDistributing = false;
};

