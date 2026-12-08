#include "pch.h"
#include "DBConnectionPool.h"

DBConnectionPool::DBConnectionPool()
{
}

DBConnectionPool::~DBConnectionPool()
{
    Clear();
}

bool DBConnectionPool::Connect(DBConnectInfo cDBConnectInfo)
{
    LockGuard cGuard(m_cMutex);

    ASSERT_CRASH(m_hEnviroment == SQL_NULL_HANDLE);   // 두 번 호출 방지

    if (::SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &m_hEnviroment) != SQL_SUCCESS)
        return false;

    if (::SQLSetEnvAttr(m_hEnviroment, SQL_ATTR_ODBC_VERSION, reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3), 0) != SQL_SUCCESS)
        return false;

    for (int32 i = 0; i < cDBConnectInfo.m_iDBConnectionPoolCount; ++i)
    {

        DBConnection* pConnection = xnew<DBConnection>();
        if (pConnection == nullptr)
            continue;

        if (!pConnection->Connect(m_hEnviroment, cDBConnectInfo.GetConnectionString().c_str()))
        {
            xdelete(pConnection);
            return false;
        }

        m_vConnections.push_back(pConnection);
        m_iTotalConnectionCount++;
    }
    return true;
}

void DBConnectionPool::Clear()
{
    LockGuard cGuard(m_cMutex);

    ASSERT_CRASH(static_cast<int32>(m_vConnections.size()) == m_iTotalConnectionCount);

    for (DBConnection* pConnection : m_vConnections)
    {
        if (pConnection != nullptr)
        {
            pConnection->Disconnect();
            xdelete(pConnection);
        }
    }

    if (m_hEnviroment != SQL_NULL_HANDLE)
    {
        ::SQLFreeHandle(SQL_HANDLE_ENV, m_hEnviroment);
        m_hEnviroment = SQL_NULL_HANDLE;
    }

    m_vConnections.clear();
}

DBConnection* DBConnectionPool::Pop()
{
    UniqueLock cLock(m_cMutex);
    m_cCondVar.wait(cLock, [this]() {return m_vConnections.empty() == false; });

    DBConnection* pConnection = m_vConnections.back();
    m_vConnections.pop_back();

    return pConnection;
}

void DBConnectionPool::Push(DBConnection* pConnection)
{
    //클리어 작업 반환전 초기화
    pConnection->Unbind();
    {
        LockGuard cGuard(m_cMutex);
        m_vConnections.push_back(pConnection);
    }
    m_cCondVar.notify_one();
}
