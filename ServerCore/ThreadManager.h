#pragma once

#include <thread>
#include <functional>

//---------------------------------------
// ThreadManager
//---------------------------------------

class ThreadManager
{
public:
    ThreadManager();
    ~ThreadManager();

    void Launch(std::function<void(void)> fnCallback);
    void Join();

    static void InitTLS();
    static void DestroyTLS();

    static void DoGlobalTaskQueue();
    static void DistributeReservedTasks();

private:
    Mutex m_cLock;
    std::vector<std::thread> m_vThreads;
};

