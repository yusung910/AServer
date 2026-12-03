#pragma once
#include "DBConnection.h"
class DBConnectionPool
{
public:
    DBConnectionPool();
    ~DBConnectionPool();

    bool Connect(int32 iConnectionCount, const WCHAR* szConnectionString);
    void Clear();

    DBConnection* Pop();
    void Push(DBConnection* pConnection);

private:
    USE_LOCK;
    SQLHENV m_hEnviroment = SQL_NULL_HANDLE;
    Vector<DBConnection*> m_vConnections;

};

