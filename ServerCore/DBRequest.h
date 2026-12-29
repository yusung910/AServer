#pragma once
#include <optional>
#include "TaskQueue.h"
#include "DBConnection.h"
#include "DBTask.h"

template<typename RowType, typename OwnerType, typename SessionType>
bool TaskQueue::RequestDB(DBType eType, const std::shared_ptr<SessionType>& pSession, RowType cParam,
    void (OwnerType::* fnCallback)(bool, const std::shared_ptr<SessionType>&, RowType&, RowType*))
{
    auto pParam = MakeShared<RowType>(std::move(cParam));
    auto pRow = MakeShared<std::optional<RowType>>();

    auto funcDBWork = [pParam, pRow](DBConnection* pcDBConn) -> bool
        {
            return ExecuteDBRows(*pcDBConn, *pParam,
                [&](const RowType& cRow) {
                    pRow->emplace(cRow);
                    return false;
                });
        };
    TaskQueueRef pOwner = shared_from_this();
    auto funcCallback = [pOwner, pParam, pRow, fnCallback, pSession](bool bIsSuccess)
    {
        OwnerType* pcOwner = static_cast<OwnerType*>(pOwner.get());
        RowType* pResult = pRow->has_value() ? &pRow->value() : nullptr;
        (pcOwner->*fnCallback)(bIsSuccess, pSession, *pParam, pResult);
    };
    return PushDBTask(eType, pSession->GetDBKey(), MakeShared<DBTask>(pOwner, funcDBWork, funcCallback));
}

template<typename RowType, typename OwnerType, typename SessionType>
bool TaskQueue::RequestDB(DBType eType, const std::shared_ptr<SessionType>& pSession, RowType cParam
    , void(OwnerType::* fnCallback)(bool, const std::shared_ptr<SessionType>&, RowType&, Vector<RowType>&))
{
    using SPType = typename RowType::SPType;
    auto pParam = MakeShared<RowType>(std::move(cParam));
    auto pRows = MakeShared<Vector<RowType>>();
    auto funcDBWork = [pParam, pRows](DBConnection* pcDBConn) -> bool
        {
            return ExecuteDBRows(*pcDBConn, *pParam,
                [&](const RowType& cRow) {
                    pRows->push_back(cRow);
                    return true;
                });
        };

    TaskQueueRef pOwner = shared_from_this();
    auto funcCallback = [pOwner, pParam, pRows, fnCallback, pSession](bool bIsSuccess) mutable
    {
        OwnerType* pcOwner = static_cast<OwnerType*>(pOwner.get());
        (pcOwner->*fnCallback)(bIsSuccess, pSession, *pParam, *pRows);
    };
    return PushDBTask(eType, pSession->GetDBKey(), MakeShared<DBTask>(pOwner, funcDBWork, funcCallback));
}


template<typename RowType, typename FnOnRow>
bool TaskQueue::ExecuteDBRows(DBConnection& cConn, const RowType& cParam, FnOnRow&& fnOnRow)
{
    using SPType = typename RowType::SPType;
    RowType cRow = cParam;
    SPType cSP(cConn);

    if constexpr (requires { cSP.In_Row(cRow); })
        cSP.In_Row(cRow);
    if constexpr (requires { cSP.Out_Row(cRow); })
        cSP.Out_Row(cRow);

    if (cSP.Execute() == false)
        return false;

    if constexpr (requires { cSP.Out_Row(cRow); })
    {
        while (cSP.Fetch())
        {
            if (fnOnRow(cRow) == false)
                break;
            cRow = cParam;
        }
    }
    return true;    // 0건도 성공
}
