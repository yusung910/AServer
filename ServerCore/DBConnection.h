#pragma once
#include <sql.h>
#include <sqlext.h>
enum
{
    WVARCHAR_MAX = 4000,
    BINARY_MAX = 8000
};

//Driver={ODBC Driver 17 for SQL Server};Server=192.168.45.70,14350;Database=Account;UID=pgdba;PWD=ys137985246!
struct DBConnectionInfo
{
    String m_strDriver;
    String m_strIP;
    String m_strDatabase;
    String m_strUID;
    String m_strPWD;

};
class DBConnection
{
public:
    bool Connect(SQLHENV hEnviroment, const WCHAR* szConnectionString);
    void Clear();

    bool Execute(const WCHAR* szQuery);
    bool Fetch();
    int32 GetRowCount();
    void Unbind();

    void Disconnect()
    {
        Clear();
    }

public:
    //---------------------------------------------------------------------
    // BindParam : 쿼리의 '?' 자리에 입력값 바인딩 (1부터 시작)
    //  - pValue, pIdx 는 Execute() 가 끝날 때까지 살아있어야 함 (ODBC 가 주소를 보관했다가 Execute 시점에 읽음)
    //  - 문자열 iSize : 문자열이 담긴 버퍼의 "바이트" 크기 (예: sizeof(szName)). 그 안에서 NULL 문자 전까지가 값
    //  - 바이너리 iSize : 데이터 바이트 수
    //  - 문자열/바이너리에 nullptr 을 넘기면 DB 에 NULL 로 들어감
    //
    // BindCol : SELECT 결과 컬럼을 받을 버퍼 바인딩 (1부터 시작), Execute 전에 호출
    //  - 문자열 iSize : 받을 버퍼의 "바이트" 크기 (예: sizeof(szName)), NULL 문자 포함 공간 필요
    //  - Fetch 후 *pIdx == SQL_NULL_DATA 이면 해당 컬럼 값이 NULL
    //
    // ※ int8 은 SQL Server tinyint(0~255) 와 범위가 다름 : 128 이상 값은 범위 초과 에러
    //---------------------------------------------------------------------
    bool BindParam(int32 iParamIdx, bool* pValue, SQLLEN* pIdx);
    bool BindParam(int32 iParamIdx, float* pValue, SQLLEN* pIdx);
    bool BindParam(int32 iParamIdx, double* pValue, SQLLEN* pIdx);
    bool BindParam(int32 iParamIdx, int8* pValue, SQLLEN* pIdx);
    bool BindParam(int32 iParamIdx, int16* pValue, SQLLEN* pIdx);
    bool BindParam(int32 iParamIdx, int32* pValue, SQLLEN* pIdx);
    bool BindParam(int32 iParamIdx, int64* pValue, SQLLEN* pIdx);
    bool BindParam(int32 iParamIdx, TIMESTAMP_STRUCT* pValue, SQLLEN* pIdx);
    bool BindParam(int32 iParamIdx, const WCHAR* szString, SQLLEN* pIdx);
    bool BindParam(int32 iParamIdx, BYTE* pBin, int32 iSize, SQLLEN* pIdx);
    
    bool BindCol(int32 iParamIdx, bool* pValue, SQLLEN* pIdx);
    bool BindCol(int32 iParamIdx, float* pValue, SQLLEN* pIdx);
    bool BindCol(int32 iParamIdx, double* pValue, SQLLEN* pIdx);
    bool BindCol(int32 iParamIdx, int8* pValue, SQLLEN* pIdx);
    bool BindCol(int32 iParamIdx, int16* pValue, SQLLEN* pIdx);
    bool BindCol(int32 iParamIdx, int32* pValue, SQLLEN* pIdx);
    bool BindCol(int32 iParamIdx, int64* pValue, SQLLEN* pIdx);
    bool BindCol(int32 iParamIdx, TIMESTAMP_STRUCT* pValue, SQLLEN* pIdx);
    bool BindCol(int32 iParamIdx, WCHAR* szString, int32 iSize, SQLLEN* pIdx);
    bool BindCol(int32 iParamIdx, BYTE* pBin, int32 iSize, SQLLEN* pIdx);


private:
    bool BindParam(SQLUSMALLINT iParamIdx, SQLSMALLINT iCType, SQLSMALLINT iSqlType, SQLULEN iColumnSize, SQLPOINTER pValue, SQLLEN* pIdx, SQLSMALLINT iDecimalDigits = 0);
    bool BindCol(SQLUSMALLINT iColIdx, SQLSMALLINT iCType, SQLULEN iLen, SQLPOINTER pValue, SQLLEN* pIdx);
    void HandleError(SQLRETURN iReturn, SQLSMALLINT iHandleType, SQLHANDLE hHandle = SQL_NULL_HANDLE);

private:
    SQLHDBC m_hConnection = SQL_NULL_HANDLE;
    SQLHSTMT m_hStatement = SQL_NULL_HANDLE;

    DBConnectionInfo m_cDBConnectionInfo;
};

