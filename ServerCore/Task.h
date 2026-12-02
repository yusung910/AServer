#pragma once
#include <functional>


using CallbackType = std::function<void()>;

class Task
{
public:
    Task(CallbackType&& _funcCallback) : m_funcCallback(std::move(_funcCallback))
    {

    }

    template<typename T, typename ReturnType, typename... Args>
    Task(std::shared_ptr<T> pcOwner, ReturnType(T::* _funcCallback)(Args...), Args&&... _args)
    {
        m_funcCallback = [pcOwner, _funcCallback, _args...]()
        {
            (pcOwner.get()->*_funcCallback)(_args...);
        };
    };

    void Execute()
    {
        m_funcCallback();
    }

private:
    CallbackType m_funcCallback;
};