#include "pch.h"
#include "DBConnection.h"

namespace
{
    // 이 크기를 넘으면 nvarchar(max) / varbinary(max) 로 보냄
    constexpr SQLULEN WVARCHAR_MAX_LEN = 4000;   // nvarchar(n) 최대 문자 수
    constexpr SQLULEN VARBINARY_MAX_LEN = 8000;  // varbinary(n) 최대 바이트 수

    // SQL Server ODBC : ColumnSize 0 (= SQL_SS_LENGTH_UNLIMITED) 이면 (max) 타입.
    // SQL_WLONGVARCHAR / SQL_LONGVARBINARY 를 쓰면 구형 ntext / image 로 전송되어 LEN() 등에서 에러남
    constexpr SQLULEN SS_LENGTH_UNLIMITED = 0;

    // TIMESTAMP_STRUCT 를 datetime2(7) 정밀도로 전송 : "yyyy-mm-dd hh:mm:ss.fffffff"
    constexpr SQLULEN TIMESTAMP_COLUMN_SIZE = 27;
    constexpr SQLSMALLINT TIMESTAMP_DECIMAL_DIGITS = 7;
}

bool DBConnection::Connect(SQLHENV hEnviroment, const WCHAR* szConnectionString)
{
    if (::SQLAllocHandle(SQL_HANDLE_DBC, hEnviroment, &m_hConnection) != SQL_SUCCESS)
        return false;
    WCHAR szStringBuffer[MAX_PATH] = {};
    ::wcscpy_s(szStringBuffer, szConnectionString);

    WCHAR szResultString[MAX_PATH] = {};
    SQLSMALLINT iResultStringLen = 0;

    SQLRETURN iReturn = ::SQLDriverConnectW(
        m_hConnection
        , nullptr
        , reinterpret_cast<SQLWCHAR*>(szStringBuffer)
        , _countof(szStringBuffer)
        , OUT reinterpret_cast<SQLWCHAR*>(szResultString)
        , MAX_PATH
        , OUT & iResultStringLen
        , SQL_DRIVER_NOPROMPT);

    //커넥션 체크
    if (iReturn != SQL_SUCCESS && iReturn != SQL_SUCCESS_WITH_INFO)
    {
        HandleError(iReturn, SQL_HANDLE_DBC, m_hConnection);
        return false;
    }

    if (::SQLAllocHandle(SQL_HANDLE_STMT, m_hConnection, &m_hStatement) != SQL_SUCCESS)
    {
        HandleError(iReturn, SQL_HANDLE_STMT, m_hStatement);
        return false;
    }

    return (iReturn == SQL_SUCCESS || iReturn == SQL_SUCCESS_WITH_INFO);
}

void DBConnection::Clear()
{
    if (m_hStatement != SQL_NULL_HANDLE)
    {
        ::SQLFreeHandle(SQL_HANDLE_STMT, m_hStatement);
        m_hStatement = SQL_NULL_HANDLE;
    }
    if (m_hConnection != SQL_NULL_HANDLE)
    {
        ::SQLDisconnect(m_hConnection);
        ::SQLFreeHandle(SQL_HANDLE_DBC, m_hConnection);
        m_hConnection = SQL_NULL_HANDLE;
    }
}

bool DBConnection::Execute(const WCHAR* szQuery)
{
    SQLRETURN iReturn = ::SQLExecDirectW(m_hStatement, (SQLWCHAR*)(szQuery), SQL_NTSL);
    if (iReturn == SQL_SUCCESS || iReturn == SQL_SUCCESS_WITH_INFO)
        return true;

    HandleError(iReturn, SQL_HANDLE_STMT, m_hStatement);

    return false;
}

bool DBConnection::Fetch()
{
    SQLRETURN iReturn = ::SQLFetch(m_hStatement);

    switch (iReturn)
    {
    case SQL_SUCCESS:
    case SQL_SUCCESS_WITH_INFO:
        return true;

    case SQL_NO_DATA:
        return false;
        
    case SQL_ERROR:
        HandleError(iReturn, SQL_HANDLE_STMT, m_hStatement);
        return false;

    default:
        return true;
    }
    return false;
}

int32 DBConnection::GetRowCount()
{
    SQLLEN iRowCount = 0;
    SQLRETURN iReturn = ::SQLRowCount(m_hStatement, OUT & iRowCount);

    if (iReturn == SQL_SUCCESS || iReturn == SQL_SUCCESS_WITH_INFO)
        return static_cast<int32>(iRowCount);

    return -1;
}

void DBConnection::Unbind()
{
    ::SQLFreeStmt(m_hStatement, SQL_UNBIND);
    ::SQLFreeStmt(m_hStatement, SQL_RESET_PARAMS);
    ::SQLFreeStmt(m_hStatement, SQL_CLOSE);
}


//-----------------------------------------------------------------------------
// BindParam (public)
//-----------------------------------------------------------------------------
bool DBConnection::BindParam(int32 iParamIdx, bool* pValue, SQLLEN* pIdx)
{
    return BindParam(iParamIdx, SQL_C_BIT, SQL_BIT, sizeof(bool), pValue, pIdx);
}

bool DBConnection::BindParam(int32 iParamIdx, float* pValue, SQLLEN* pIdx)
{
    return BindParam(iParamIdx, SQL_C_FLOAT, SQL_REAL, sizeof(float), pValue, pIdx);
}

bool DBConnection::BindParam(int32 iParamIdx, double* pValue, SQLLEN* pIdx)
{
    return BindParam(iParamIdx, SQL_C_DOUBLE, SQL_DOUBLE, sizeof(double), pValue, pIdx);
}

bool DBConnection::BindParam(int32 iParamIdx, int8* pValue, SQLLEN* pIdx)
{
    return BindParam(iParamIdx, SQL_C_STINYINT, SQL_TINYINT, sizeof(int8), pValue, pIdx);
}

bool DBConnection::BindParam(int32 iParamIdx, int16* pValue, SQLLEN* pIdx)
{
    return BindParam(iParamIdx, SQL_C_SHORT, SQL_SMALLINT, sizeof(int16), pValue, pIdx);
}

bool DBConnection::BindParam(int32 iParamIdx, int32* pValue, SQLLEN* pIdx)
{
    return BindParam(iParamIdx, SQL_C_LONG, SQL_INTEGER, sizeof(int32), pValue, pIdx);
}

bool DBConnection::BindParam(int32 iParamIdx, int64* pValue, SQLLEN* pIdx)
{
    return BindParam(iParamIdx, SQL_C_SBIGINT, SQL_BIGINT, sizeof(int64), pValue, pIdx);
}

bool DBConnection::BindParam(int32 iParamIdx, TIMESTAMP_STRUCT* pValue, SQLLEN* pIdx)
{
    return BindParam(iParamIdx, SQL_C_TYPE_TIMESTAMP, SQL_TYPE_TIMESTAMP,
        sizeof(TIMESTAMP_COLUMN_SIZE), pValue, pIdx);
}

bool DBConnection::BindParam(int32 iParamIdx, const WCHAR* szString, SQLLEN* pIdx)
{
    SQLULEN iStringSize = static_cast<SQLULEN>(::wcslen(szString) + 1) * 2;
    *pIdx = SQL_NTSL;
    if(iStringSize > WVARCHAR_MAX)
        return BindParam(iParamIdx, SQL_C_WCHAR, SQL_WLONGVARCHAR, iStringSize, (SQLPOINTER)(szString), pIdx);
    else
        return BindParam(iParamIdx, SQL_C_WCHAR, SQL_WVARCHAR, iStringSize, (SQLPOINTER)(szString), pIdx);
}

bool DBConnection::BindParam(int32 iParamIdx, BYTE* pBin, int32 iSize, SQLLEN* pIdx)
{
    if (pBin == nullptr)
    {
        *pIdx = SQL_NULL_DATA;
        iSize = 1;
    }
    else
    {
        *pIdx = iSize;
    }

    if (iSize > BINARY_MAX)
        return BindParam(iParamIdx, SQL_C_BINARY, SQL_LONGVARBINARY, iSize, (BYTE*)pBin, pIdx);
    else
        return BindParam(iParamIdx, SQL_C_BINARY, SQL_VARBINARY, iSize, (BYTE*)pBin, pIdx);
}

//-----------------------------------------------------------------------------
// BindCol (public)
//-----------------------------------------------------------------------------
bool DBConnection::BindCol(int32 iParamIdx, bool* pValue, SQLLEN* pIdx)
{
    return BindCol(iParamIdx, SQL_C_BIT, sizeof(bool), pValue, pIdx);
}

bool DBConnection::BindCol(int32 iParamIdx, float* pValue, SQLLEN* pIdx)
{
    return BindCol(iParamIdx, SQL_C_FLOAT, sizeof(float), pValue, pIdx);
}

bool DBConnection::BindCol(int32 iParamIdx, double* pValue, SQLLEN* pIdx)
{
    return BindCol(iParamIdx, SQL_C_DOUBLE, sizeof(double), pValue, pIdx);
}

bool DBConnection::BindCol(int32 iParamIdx, int8* pValue, SQLLEN* pIdx)
{
    return BindCol(iParamIdx, SQL_C_TINYINT, sizeof(int8), pValue, pIdx);
}

bool DBConnection::BindCol(int32 iParamIdx, int16* pValue, SQLLEN* pIdx)
{
    return BindCol(iParamIdx, SQL_C_SHORT, sizeof(int16), pValue, pIdx);
}

bool DBConnection::BindCol(int32 iParamIdx, int32* pValue, SQLLEN* pIdx)
{
    return BindCol(iParamIdx, SQL_C_LONG, sizeof(int32), pValue, pIdx);
}

bool DBConnection::BindCol(int32 iParamIdx, int64* pValue, SQLLEN* pIdx)
{
    return BindCol(iParamIdx, SQL_C_SBIGINT, sizeof(int64), pValue, pIdx);
}

bool DBConnection::BindCol(int32 iParamIdx, TIMESTAMP_STRUCT* pValue, SQLLEN* pIdx)
{
    return BindCol(iParamIdx, SQL_C_TYPE_TIMESTAMP, sizeof(TIMESTAMP_STRUCT), pValue, pIdx);
}

bool DBConnection::BindCol(int32 iParamIdx, WCHAR* szString, int32 iSize, SQLLEN* pIdx)
{
    // iSize : 버퍼의 바이트 크기. 최소한 NULL 문자 하나는 들어가야 함
    if (szString == nullptr || iSize < static_cast<int32>(sizeof(WCHAR)))
        return false;

    return BindCol(iParamIdx, SQL_C_WCHAR, iSize, szString, pIdx);
}

bool DBConnection::BindCol(int32 iParamIdx, BYTE* pBin, int32 iSize, SQLLEN* pIdx)
{
    if (pBin == nullptr || iSize <= 0)
        return false;

    return BindCol(iParamIdx, SQL_C_BINARY, static_cast<SQLULEN>(iSize), pBin, pIdx);
}

//-----------------------------------------------------------------------------
// private helper
//-----------------------------------------------------------------------------
bool DBConnection::BindParam(SQLUSMALLINT iParamIdx, SQLSMALLINT iCType, SQLSMALLINT iSqlType, SQLULEN iColumnSize, SQLPOINTER pValue, SQLLEN* pIdx, SQLSMALLINT iDecimalDigits)
{
    SQLRETURN iReturn = ::SQLBindParameter(m_hStatement, iParamIdx, SQL_PARAM_INPUT, iCType, iSqlType, iColumnSize, iDecimalDigits, pValue, 0, pIdx);
    if (iReturn != SQL_SUCCESS && iReturn != SQL_SUCCESS_WITH_INFO)
    {
        HandleError(iReturn, SQL_HANDLE_STMT, m_hStatement);
        return false;
    }
    return true;
}

bool DBConnection::BindCol(SQLUSMALLINT iColIdx, SQLSMALLINT iCType, SQLULEN iLen, SQLPOINTER pValue, SQLLEN* pIdx)
{
    SQLRETURN iReturn = ::SQLBindCol(m_hStatement, iColIdx, iCType, pValue, iLen, pIdx);
    if (iReturn != SQL_SUCCESS && iReturn != SQL_SUCCESS_WITH_INFO)
    {
        HandleError(iReturn, SQL_HANDLE_STMT, m_hStatement);
        return false;
    }

    return true;
}

void DBConnection::HandleError(SQLRETURN iReturn, SQLSMALLINT iHandleType, SQLHANDLE hHandle)
{
    if (iReturn == SQL_SUCCESS)
        return;

    if (hHandle == SQL_NULL_HANDLE)
        hHandle = (iHandleType == SQL_HANDLE_DBC) ? m_hConnection : m_hStatement;

    if (hHandle == SQL_NULL_HANDLE)
        return;

    std::wcout.imbue(std::locale("kor"));

    SQLSMALLINT iIdx = 1;
    SQLWCHAR szState[MAX_PATH] = { 0 };
    SQLINTEGER iNativeErr = 0;
    SQLWCHAR szMsg[MAX_PATH] = { 0 };
    SQLSMALLINT iMsgLen = 0;
    SQLRETURN iErrReturn = 0;

    while (true)
    {
        iErrReturn = ::SQLGetDiagRecW(
            iHandleType
            , hHandle
            , iIdx
            , szState
            , OUT &iNativeErr
            , szMsg
            , _countof(szMsg)
            , OUT &iMsgLen);

        if (iErrReturn == SQL_NO_DATA)
            break;

        if (iErrReturn != SQL_SUCCESS && iErrReturn != SQL_SUCCESS_WITH_INFO)
            break;

        std::wcout << szMsg;

        iIdx++;
        //나중에 서비스로 구동할것이기 때문에 파일로 생성해야하거나 db에 저장해야함
    }

}
