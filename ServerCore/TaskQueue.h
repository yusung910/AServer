#pragma once
#include "Task.h"
#include "LockQueue.h"
#include "TaskTimer.h"
#include "DBConnection.h"

class DBConnection;

class TaskQueue : public std::enable_shared_from_this<TaskQueue>
{
public:
    void DoAsync(CallbackType&& funcCallback)
    {
        Push(ObjectPool<Task>::MakeShared(std::move(funcCallback)));
    };

    template<typename T, typename ReturnType, typename... Args>
    void DoAsync(ReturnType(T::* _funcCallback)(Args...), Args... args)
    {
        std::shared_ptr<T> pcOwner = std::static_pointer_cast<T>(shared_from_this());
        Push(ObjectPool<Task>::MakeShared(pcOwner, _funcCallback, std::forward<Args>(args)...));
    };

    void DoTimer(uint64 i64TickAfter, CallbackType&& funcCallback)
    {
        TaskRef pTask = ObjectPool<Task>::MakeShared(std::move(funcCallback));
        g_pTaskTimer->Reserve(i64TickAfter, shared_from_this(), pTask);
    }

    template<typename T, typename ReturnType, typename... Args>
    void DoTimer(uint64 i64TickAfter, ReturnType(T::* _funcCallback)(Args...), Args... args)
    {
        std::shared_ptr<T> pcOwner = std::static_pointer_cast<T>(shared_from_this());
        TaskRef pTask = ObjectPool<Task>::MakeShared(pcOwner, _funcCallback, std::forward<Args>(args)...);
        g_pTaskTimer->Reserve(i64TickAfter, shared_from_this(), pTask);
    };

    template<typename RowType, typename OwnerType, typename SessionType>
    bool RequestDB(DBType eType, const std::shared_ptr<SessionType>& pSession, RowType cParam,
        void (OwnerType::* fnCallback)(bool, const std::shared_ptr<SessionType>&, RowType&, RowType*));

    template<typename RowType, typename OwnerType, typename SessionType>
    bool RequestDB(DBType eType, const std::shared_ptr<SessionType>& pSession, RowType cParam,
        void (OwnerType::* fnCallback)(bool, const std::shared_ptr<SessionType>&, RowType&, Vector<RowType>&));

    template<typename RowType, typename FnOnRow>
    static bool ExecuteDBRows(DBConnection& cConn, const RowType& cParam, FnOnRow&& fnOnRow);


public:
    void Push(TaskRef pcTask, bool bIsPushOnly = false);
    void Execute();

private:
    LockQueue<TaskRef> m_TaskQueue;
    Atomic<int32> m_iTaskCount;
};