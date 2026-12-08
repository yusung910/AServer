#pragma once
#include "DBConnection.h"

struct DBConnectInfo
{
    String m_strDriver;         // ODBC Driver 17 for SQL Server
    String m_strDatabase;
    String m_strIP;
    int32 m_iPort = 0;          // 0 -> driver default (1433)
    String m_strUID;
    String m_strPWD;
    int32 m_iDBConnectionPoolCount = 1;

    // Driver={...};Server=IP,Port;Database=...;UID=...;PWD=...
    //  returned by value : the caller owns the string (use .c_str() while it is alive)
    //  empty when a required value is missing
    String GetConnectionString() const
    {
        if (m_strDatabase.empty() || m_strDriver.empty() || m_strIP.empty() || m_strUID.empty() || m_strPWD.empty())
            return String();

        String strServer = m_strIP;
        if (m_iPort > 0)
            strServer += L"," + ToWString(m_iPort);

        String strResult;
        strResult += L"Driver=" + Escape(m_strDriver, true) + L";";
        strResult += L"Server=" + Escape(strServer) + L";";
        strResult += L"Database=" + Escape(m_strDatabase) + L";";
        strResult += L"UID=" + Escape(m_strUID) + L";";
        strResult += L"PWD=" + Escape(m_strPWD) + L";";
        return strResult;
    }

private:
    static String ToWString(int32 iValue)
    {
        WCHAR szBuffer[16] = {};
        ::swprintf_s(szBuffer, L"%d", iValue);
        return String(szBuffer);
    }

    // ODBC : a value with ; { } or edge spaces must be wrapped as {value}, '}' inside doubled to '}}'
    static String Escape(const String& strValue, bool bAlwaysBrace = false)
    {
        const bool bNeedBrace = bAlwaysBrace
            || strValue.find_first_of(L";{}") != String::npos
            || strValue.front() == L' ' || strValue.back() == L' ';
        if (bNeedBrace == false)
            return strValue;

        String strResult = L"{";
        for (WCHAR ch : strValue)
        {
            strResult += ch;
            if (ch == L'}')
                strResult += L'}';
        }
        strResult += L'}';
        return strResult;
    }
};
class DBConnectionPool
{
public:
    DBConnectionPool();
    ~DBConnectionPool();

    DBConnectInfo& GetDBConnectionInfo() { return m_cConnectionInfo; };

    bool Connect(DBConnectInfo cDBConnectInfo);
    void Clear();

    DBConnection* Pop();
    void Push(DBConnection* pConnection);

private:
    SQLHENV m_hEnviroment = SQL_NULL_HANDLE;
    Vector<DBConnection*> m_vConnections;
    DBConnectInfo m_cConnectionInfo;
    Mutex m_cMutex;
    CondVar m_cCondVar;
    int32 m_iTotalConnectionCount = 0;
};

