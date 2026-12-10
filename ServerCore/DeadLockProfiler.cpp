#include "pch.h"
#include "DeadLockProfiler.h"

//-----------------------------------------------
// DeadLockProfiler
//-----------------------------------------------

void DeadLockProfiler::PushLock(const char* szName)
{
    LockGuard cGuard(m_cLock);

    //아이디를 찾거나 발급
    int32 iLockID = 0;

    auto itFind = m_mapNameToID.find(szName);
    if (itFind == m_mapNameToID.end())
    {
        iLockID = static_cast<int32>(m_mapNameToID.size());
        m_mapNameToID[szName] = iLockID;

        m_mapIdToName[iLockID] = szName;
    }
    else
    {
        iLockID = itFind->second;
    }


    // 잡고 있는 lock이 있었다면
    if (l_stkLockStack.empty() == false)
    {
        //기존에 발견되지 않은 케이스라면 데드락 여부 다시 확인.
        const int32 iPrevID = l_stkLockStack.top();
        if (iLockID != iPrevID)
        {
            std::set<int32>& setHistory = m_mapLockHistory[iPrevID];
            if (setHistory.find(iLockID) == setHistory.end())
            {
                setHistory.insert(iLockID);
                CheckCycle();
            }
        }
    }
    
    l_stkLockStack.push(iLockID);
}

void DeadLockProfiler::PopLock(const char* szName)
{
    LockGuard cGuard(m_cLock);

    if (l_stkLockStack.empty())
        CRASH("MULTIPLE_UNLOCK");

    int32 iLockID = m_mapNameToID[szName];

    if(l_stkLockStack.top() != iLockID)
        CRASH("INVALID_UNLOCK");


    l_stkLockStack.pop();
}

void DeadLockProfiler::CheckCycle()
{
    //사이클 확인을 위한 초기값세팅
    const int32 iLockCount = static_cast<int32>(m_mapNameToID.size());
    //방문이 안된 경우로 세팅(-1)
    m_vDiscoveredOrder = std::vector<int32>(iLockCount, -1);
    m_iDiscoveredCount = 0;
    m_vFinished = std::vector<bool>(iLockCount, false);
    m_vParent = std::vector<int32>(iLockCount, -1);

    for (int32 iLockID = 0; iLockID < iLockCount; iLockID++)
        DepthFirstSearch(iLockID);


    //연산이 끝났으면 정리
    m_vDiscoveredOrder.clear();
    m_vFinished.clear();
    m_vParent.clear();
}

void DeadLockProfiler::DepthFirstSearch(int32 iHere)
{
    if (m_vDiscoveredOrder[iHere] != -1)
        return;

    m_vDiscoveredOrder[iHere] = m_iDiscoveredCount++;

    auto itFind = m_mapLockHistory.find(iHere);

    if (itFind == m_mapLockHistory.end())
    {
        m_vFinished[iHere] = true;
        return;
    }

    std::set<int32>& setNext = itFind->second;
    for (int32 iThere : setNext)
    {
        if (m_vDiscoveredOrder[iThere] == -1)
        {
            m_vParent[iThere] = iHere;
            DepthFirstSearch(iThere);
            continue;
        }

        //here가 there보다 먼저 발견되었다면, there는 here의 후손이다. (순방향 간선)
        if (m_vDiscoveredOrder[iHere] < m_vDiscoveredOrder[iThere])
            continue;

        //순방향이 아니고, Dfs(there)가 아직 종요하지 않았다면, there는 here의 부모이다.(역방향 간선)
        if (m_vFinished[iThere] == false)
        {
            printf("%s -> %s\n", m_mapIdToName[iHere], m_mapIdToName[iThere]);
            int32 iNow = iHere;
            while (true)
            {
                printf("%s -> %s\n", m_mapIdToName[m_vParent[iNow]], m_mapIdToName[iNow]);
                iNow = m_vParent[iNow];
                if (iNow == iThere)
                    break;

            }
            CRASH("DEADLOCK_DETECTED");
        }
    }

    m_vFinished[iHere] = true;
}
