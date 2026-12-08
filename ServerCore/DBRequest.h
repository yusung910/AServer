#pragma once
#include "TaskQueue.h"
#include "DBConnection.h"
#include "DBTask.h"

template<typename SPType, typename OwnerType, typename... FnArgs, typename... CallArgs>
bool TaskQueue::RequestDB(DBType eType, uint64 i64Key, DBRow<SPType> cRow,
    void (OwnerType::* fnCallback)(bool, DBRow<SPType>&, FnArgs...), CallArgs&&... args)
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
    auto funcCallback = [pOwner, pRow, fnCallback, ...captured = std::forward<CallArgs>(args)](bool bIsSuccess) mutable
        {
            OwnerType* pcOwner = static_cast<OwnerType*>(pOwner.get());
            (pcOwner->*fnCallback)(bIsSuccess, *pRow, captured...);
        };

    return PushDBTask(eType, i64Key, MakeShared<DBTask>(pOwner, funcDBWork, funcCallback));
}