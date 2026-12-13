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

    static std::thread CreateThread(std::function<void(void)> fnCallback);
    void Launch(std::function<void(void)> fnCallback);
    void Join();

    static void InitTLS();
    static void DestroyTLS();

    static void DoGlobalTaskQueue();
    static void DistributeReservedTasks();

    static uint32 GetCoreCount();
private:
    Mutex m_cLock;
    std::vector<std::thread> m_vThreads;
};

