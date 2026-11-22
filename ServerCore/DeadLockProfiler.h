#pragma once
#include <stack>
#include <map>
#include <vector>

//-----------------------------------------------
// DeadLockProfiler
//-----------------------------------------------

class DeadLockProfiler
{
public:
    void PushLock(const char* name);
    void PopLock(const char* name);

    void CheckCycle();

private:
    void DepthFirstSearch(int32 here);


private:
    std::unordered_map<const char*, int32> _nameToID;
    std::unordered_map<int32, const char*> _idToName;

    std::map<int32, std::set<int32>> _lockHistory;

    Mutex _lock;

private:
    //노드가 발견된 순서를 기록하는 배열
    std::vector<int32> _discoveredOrder;

    //노드가 발견된 순서
    int32 _discoveredCount = 0;

    //Dfs(i)가 종료되었는지 여부
    std::vector<bool> _finished;

    //부모
    std::vector<int32> _parent;

};

