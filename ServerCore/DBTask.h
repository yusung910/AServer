#pragma once
#include <functional>

class DBConnection;

class DBTask
{
public:

    using DBWorkFunc = std::function<bool(DBConnection* pcDBConn)>;
    using CallbackFunc = std::function<void(bool bIsSuccess)>;

    DBTask(std::weak_ptr<TaskQueue> pcOwner, DBWorkFunc funcDBWork, CallbackFunc funcCallback = nullptr)
        : m_pcOwner(std::move(pcOwner))
        , m_funcDBWorkFunc(std::move(funcDBWork))
        , m_funcCallFunc(std::move(funcCallback))
    {
    }
    void Execute(DBConnection* pcDBConn)
    {
        const bool bIsSuccess = m_funcDBWorkFunc(pcDBConn);
        if (m_funcCallFunc == nullptr)
            return;

        TaskQueueRef pcOwner = m_pcOwner.lock();
        if (pcOwner == nullptr)
            return;

        CallbackType funcTask = [pcOwner, funcCallback = m_funcCallFunc, bIsSuccess]() {
            funcCallback(bIsSuccess);
        };

        pcOwner->Push(ObjectPool<Task>::MakeShared(std::move(funcTask)), true);
    }
private:
    std::weak_ptr<TaskQueue> m_pcOwner;
    DBWorkFunc m_funcDBWorkFunc;
    CallbackFunc m_funcCallFunc;

};

