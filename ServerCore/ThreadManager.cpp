#include "pch.h"
#include "ThreadManager.h"
#include "CoreTLS.h"
#include "CoreGlobal.h"
#include "GlobalTaskQueue.h"

ThreadManager::ThreadManager()
{
    // Main Thread
    InitTLS();
}

ThreadManager::~ThreadManager()
{
    Join();
}

std::thread ThreadManager::CreateThread(std::function<void(void)> fnCallback)
{
    return std::thread([fnCallback]() {
        InitTLS();
        fnCallback();
        DestroyTLS();
    });
}

void ThreadManager::Launch(std::function<void(void)> fnCallback)
{
    LockGuard cGuard(m_cLock);

    m_vThreads.push_back(CreateThread(std::move(fnCallback)));
}

void ThreadManager::Join()
{
    for (std::thread& cThread : m_vThreads)
    {
        if (cThread.joinable())
            cThread.join();
    }
}

void ThreadManager::InitTLS()
{
    static Atomic<uint32> s_iThreadID = 1;
    l_iThreadID = s_iThreadID.fetch_add(1);
}

void ThreadManager::DestroyTLS()
{

}


void ThreadManager::DoGlobalTaskQueue()
{
    while (true)
    {
        uint64 i64Now = ::GetTickCount64();
        if (i64Now > l_i64EndTickCount)
            break;

        TaskQueueRef pTaskQueue = g_pGlobalTaskQueue->Pop();
        if (pTaskQueue == nullptr)
            return;
        pTaskQueue->Execute();
    }
}
void ThreadManager::DistributeReservedTasks()
{
    const uint64 i64Now = ::GetTickCount64();

    g_pTaskTimer->Distribute(i64Now);
}

uint32 ThreadManager::GetCoreCount()
{
    // 논리 프로세서 수, 조회 실패(0) 시 최소 1
    return (std::max)(1u, std::thread::hardware_concurrency());
}