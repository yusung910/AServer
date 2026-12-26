#pragma once
#include "TaskQueue.h"
#include "DBConnection.h"
#include "DBTask.h"

template<typename SPType, typename OwnerType, typename... FnArgs, typename... CallArgs>
bool TaskQueue::RequestDB(DBType eType, const SessionRef& pSession, DBRow<SPType> cRow,
    void (OwnerType::* fnCallback)(bool, DBRow<SPType>&, uint64, FnArgs...), CallArgs&&... args)
{
    auto pRow = MakeShared<DBRow<SPType>>(std::move(cRow));
    auto funcDBWork = [pRow](DBConnection* pcDBConn) -> bool
        {
            SPType cSP(*pcDBConn);
            if constexpr (requires { cSP.In_Row(*pRow);  })
                cSP.In_Row(*pRow);
            if constexpr (requires { cSP.Out_Row(*pRow);  })
                cSP.Out_Row(*pRow);


            if (cSP.Execute() == false)
                return false;

            if constexpr (requires { cSP.Out_Row(*pRow);  })
                return cSP.Fetch();

            return true;
        };

    TaskQueueRef pOwner = shared_from_this();
    const uint64 i64SessionID = pSession->GetSessionID();   //
    auto funcCallback = [pOwner, pRow, fnCallback, i64SessionID, ...captured = std::forward<CallArgs>(args)](bool bIsSuccess) mutable
        {
            OwnerType* pcOwner = static_cast<OwnerType*>(pOwner.get());
            (pcOwner->*fnCallback)(bIsSuccess, *pRow, i64SessionID, captured...);
        };

    return PushDBTask(eType, i64SessionID, MakeShared<DBTask>(pOwner, funcDBWork, funcCallback));
}

template<typename SPType, typename OwnerType, typename ...FnArgs, typename ...CallArgs>
bool TaskQueue::RequestDB(DBType eType, const SessionRef& pSession, DBRow<SPType> cParam
    , void(OwnerType::* fnCallback)(bool, Vector<DBRow<SPType>>&, uint64, FnArgs...), CallArgs && ...args)
{
    auto pRows = MakeShared<Vector<DBRow<SPType>>>();
    auto funcDBWork = [cParam, pRows](DBConnection* pcDBConn) -> bool
        {
            DBRow<SPType> cRow = cParam;
            SPType cSP(*pcDBConn);
            if constexpr (requires { cSP.In_Row(cRow); })
                cSP.In_Row(cRow);
            cSP.Out_Row(cRow);

            if (cSP.Execute() == false)
                return false;

            while (cSP.Fetch())          // Fetch할 때마다 cRow에 다음 줄이 채워짐
            {
                pRows->push_back(cRow);
                cRow = cParam;           // NULL 컬럼에 이전 줄 값이 남지 않게 초기화
            }
            return true;                 // 0줄도 성공
        };

    TaskQueueRef pOwner = shared_from_this();
    const uint64 i64SessionID = pSession->GetSessionID();   //
    auto funcCallback = [pOwner, pRows, fnCallback, i64SessionID, ...captured = std::forward<CallArgs>(args)](bool bIsSuccess) mutable
        {
            OwnerType* pcOwner = static_cast<OwnerType*>(pOwner.get());
            (pcOwner->*fnCallback)(bIsSuccess, *pRows, i64SessionID, captured...);
        };
    return PushDBTask(eType, i64Key, MakeShared<DBTask>(pOwner, funcDBWork, funcCallback));
}