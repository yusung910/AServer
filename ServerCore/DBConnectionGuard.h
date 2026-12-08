#pragma once
#include "DBConnectionPool.h"

class DBConnectionGuard
{
public:
    explicit DBConnectionGuard(DBConnectionPool& cPool) : m_cPool(cPool), m_pConn(cPool.Pop()) {};
    ~DBConnectionGuard()
    {
        m_cPool.Push(m_pConn);
    }

    DBConnectionGuard(const DBConnectionGuard&) = delete;
    DBConnectionGuard& operator=(const DBConnectionGuard&) = delete;
    DBConnection* Get() const { return m_pConn; }
private:
    DBConnectionPool& m_cPool;
    DBConnection* m_pConn;
};

