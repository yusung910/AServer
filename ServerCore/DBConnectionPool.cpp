#include "pch.h"
#include "DBConnectionPool.h"

DBConnectionPool::DBConnectionPool()
{
}

DBConnectionPool::~DBConnectionPool()
{
    Clear();
}

bool DBConnectionPool::Connect(int32 iConnectionCount, const WCHAR * szConnectionString)
{
    WRITE_LOCK;
    if (::SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &m_hEnviroment) != SQL_SUCCESS)
        return false;

    if (::SQLSetEnvAttr(m_hEnviroment, SQL_ATTR_ODBC_VERSION, reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3), 0) != SQL_SUCCESS)
        return false;

    for (int32 i = 0; i < iConnectionCount; ++i)
    {
        DBConnection* pConnection = xnew<DBConnection>();
        if (pConnection == nullptr)
            continue;

        if (!pConnection->Connect(m_hEnviroment, szConnectionString))
            return false;

        m_vConnections.push_back(pConnection);
    }
    return true;
}

void DBConnectionPool::Clear()
{
    WRITE_LOCK;
    if (m_hEnviroment != SQL_NULL_HANDLE)
    {
        ::SQLFreeHandle(SQL_HANDLE_ENV, m_hEnviroment);
        m_hEnviroment = SQL_NULL_HANDLE;
    }

    for (DBConnection* pConnection : m_vConnections)
    {
        if (pConnection != nullptr)
        {
            pConnection->Disconnect();
            xdelete(pConnection);
        }
    }
    m_vConnections.clear();
}

DBConnection* DBConnectionPool::Pop()
{
    WRITE_LOCK;
    if (m_vConnections.empty())
        return nullptr;
    DBConnection* pConnection = m_vConnections.back();
    m_vConnections.pop_back();

    return pConnection;
}

void DBConnectionPool::Push(DBConnection* pConnection)
{
    WRITE_LOCK;
    m_vConnections.push_back(pConnection);
}
