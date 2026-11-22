#include "pch.h"
#include "DeadLockProfiler.h"

//-----------------------------------------------
// DeadLockProfiler
//-----------------------------------------------

void DeadLockProfiler::PushLock(const char* name)
{
    LockGuard guard(_lock);

    //아이디를 찾거나 발급
    int32 lockID = 0;

    auto findIt = _nameToID.find(name);
    if (findIt == _nameToID.end())
    {
        lockID = static_cast<int32>(_nameToID.size());
        _nameToID[name] = lockID;

        _idToName[lockID] = name;
    }
    else
    {
        lockID = findIt->second;
    }


    // 잡고 있는 lock이 있었다면
    if (LLockStack.empty() == false)
    {
        //기존에 발견되지 않은 케이스라면 데드락 여부 다시 확인.
        const int32 prevID = LLockStack.top();
        if (lockID != prevID)
        {
            std::set<int32>& history = _lockHistory[prevID];
            if (history.find(lockID) == history.end())
            {
                history.insert(lockID);
                CheckCycle();
            }
        }
    }
    
    LLockStack.push(lockID);
}

void DeadLockProfiler::PopLock(const char* name)
{
    LockGuard guard(_lock);

    if (LLockStack.empty())
        CRASH("MULTIPLE_UNLOCK");

    int32 lockID = _nameToID[name];

    if(LLockStack.top() != lockID)
        CRASH("INVALID_UNLOCK");


    LLockStack.pop();
}

void DeadLockProfiler::CheckCycle()
{
    //사이클 확인을 위한 초기값세팅
    const int32 lockCount = static_cast<int32>(_nameToID.size());
    //방문이 안된 경우로 세팅(-1)
    _discoveredOrder = std::vector<int32>(lockCount, -1);
    _discoveredCount = 0;
    _finished = std::vector<bool>(lockCount, false);
    _parent = std::vector<int32>(lockCount, -1);

    for (int32 lockID = 0; lockID < lockCount; lockID++)
        DepthFirstSearch(lockID);


    //연산이 끝났으면 정리
    _discoveredOrder.clear();
    _finished.clear();
    _parent.clear();
}

void DeadLockProfiler::DepthFirstSearch(int32 here)
{
    if (_discoveredOrder[here] != -1)
        return;

    _discoveredOrder[here] = _discoveredCount++;

    auto findIt = _lockHistory.find(here);

    if (findIt == _lockHistory.end())
    {
        _finished[here] = true;
        return;
    }

    std::set<int32>& nextSet = findIt->second;
    for (int32 there : nextSet)
    {
        if (_discoveredOrder[there] == -1)
        {
            _parent[there] = here;
            DepthFirstSearch(there);
            continue;
        }

        //here가 there보다 먼저 발견되었다면, there는 here의 후손이다. (순방향 간선)
        if (_discoveredOrder[here] < _discoveredOrder[there])
            continue;

        //순방향이 아니고, Dfs(there)가 아직 종요하지 않았다면, there는 here의 부모이다.(역방향 간선)
        if (_finished[there] == false)
        {
            printf("%s -> %s\n", _idToName[here], _idToName[there]);
            int32 now = here;
            while (true)
            {
                printf("%s -> %s\n", _idToName[_parent[now]], _idToName[now]);
                now = _parent[now];
                if (now == there)
                    break;

            }
            CRASH("DEADLOCK_DETECTED");
        }
    }

    _finished[here] = true;
}
