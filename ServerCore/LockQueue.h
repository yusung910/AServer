#pragma once
template<typename T>
class LockQueue
{
public:
    void Push(T Item)
    {
        WRITE_LOCK;
        m_qItems.push(Item);
    }

    T Pop()
    {
        WRITE_LOCK;
        if (m_qItems.empty())
            return T();
        T Item = m_qItems.front();
        m_qItems.pop();
        return Item;
    }

    void PopAll(OUT Vector<T>& vecItems)
    {
        WRITE_LOCK;
        while (T item = Pop())
            vecItems.push_back(item);
    }

    void Clear()
    {
        WRITE_LOCK;
        m_qItems = Queue<T>();
    }

private:
    USE_LOCK;
    Queue<T> m_qItems;

};

