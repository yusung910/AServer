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
    void PushLock(const char* szName);
    void PopLock(const char* szName);

    void CheckCycle();

private:
    void DepthFirstSearch(int32 iHere);


private:
    std::unordered_map<const char*, int32> m_mapNameToID;
    std::unordered_map<int32, const char*> m_mapIdToName;

    std::map<int32, std::set<int32>> m_mapLockHistory;

    Mutex m_cLock;

private:
    //노드가 발견된 순서를 기록하는 배열
    std::vector<int32> m_vDiscoveredOrder;

    //노드가 발견된 순서
    int32 m_iDiscoveredCount = 0;

    //Dfs(i)가 종료되었는지 여부
    std::vector<bool> m_vFinished;

    //부모
    std::vector<int32> m_vParent;

};

