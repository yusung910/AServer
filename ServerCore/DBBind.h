#pragma once
#include "DBConnection.h"

//ParamCount, ColumnCount
template<int32 ParamCount, int32 ColumnCount>
class DBBind
{
public:
    DBBind(DBConnection& cDBConnection, const WCHAR* szQuery)
        : m_cDBConnection(cDBConnection)
        , m_szQuery(szQuery)
    {
        ::memset(m_iParamIdx, 0, sizeof(m_iParamIdx));
        ::memset(m_iColumnIdx, 0, sizeof(m_iColumnIdx));
        m_iParamFlag = 0;
        m_iColumnFlag = 0;
        m_cDBConnection.Unbind();
    }

    bool Validate()
    {
        return m_iParamFlag == ParamCount && m_iColumnFlag == ColumnCount;
    }

    bool Execute()
    {
        ASSERT_CRASH(Validate());
        return m_cDBConnection.Execute(m_szQuery);
    }

    bool Fetch()
    {
        return m_cDBConnection.Fetch();
    }

public:
    template<typename T>
    void BindParam(int32 iIdx, T& cValue)
    {
        m_cDBConnection.BindParam(iIdx + 1, &cValue, &m_iParamIdx[iIdx]);
        m_iParamFlag++;
    }

    void BindParam(int32 iIdx, const WCHAR* szValue)
    {
        m_cDBConnection.BindParam(iIdx + 1, szValue, &m_iParamIdx[iIdx]);
        m_iParamFlag++;
    }

    // WCHAR 배열은 문자열로 바인딩 (없으면 T(&)[N] 템플릿이 선택되어 바이너리로 바인딩됨)
    template<int32 N>
    void BindParam(int32 iIdx, WCHAR(&szValue)[N])
    {
        BindParam(iIdx, static_cast<const WCHAR*>(szValue));
    }

    template<int32 N>
    void BindParam(int32 iIdx, const WCHAR(&szValue)[N])
    {
        BindParam(iIdx, static_cast<const WCHAR*>(szValue));
    }

    template<typename T, int32 N>
    void BindParam(int32 iIdx, T(&arrValue)[N])
    {
        m_cDBConnection.BindParam(iIdx + 1, (BYTE*)arrValue, sizeof(T) * N, &m_iParamIdx[iIdx]);
        m_iParamFlag++;
    }

    template<typename T>
    void BindParam(int32 iIdx, T* pValue, int32 iSize)
    {
        m_cDBConnection.BindParam(iIdx + 1, (BYTE*)pValue, sizeof(T) * iSize, &m_iParamIdx[iIdx]);
        m_iParamFlag++;
    }

    template<typename T>
    void BindCol(int32 iIdx, T& cValue)
    {
        m_cDBConnection.BindCol(iIdx + 1, &cValue, &m_iColumnIdx[iIdx]);
        m_iColumnFlag++;
    }

    template<int32 N>
    void BindCol(int32 iIdx, WCHAR(&szValue)[N])
    {
        m_cDBConnection.BindCol(iIdx + 1, szValue, N - 1, &m_iColumnIdx[iIdx]);
        m_iColumnFlag++;
    }

    void BindCol(int32 iIdx, WCHAR* szValue, int32 iLen)
    {
        m_cDBConnection.BindCol(iIdx + 1, szValue, iLen - 1, &m_iColumnIdx[iIdx]);
        m_iColumnFlag++;
    }

    template<typename T, int32 N>
    void BindCol(int32 iIdx, T(&arrValue)[N])
    {
        m_cDBConnection.BindCol(iIdx + 1, &arrValue, sizeof(T) * N, &m_iColumnIdx[iIdx]);
        m_iColumnFlag++;
    }

protected:
    DBConnection& m_cDBConnection;
    const WCHAR* m_szQuery;
    SQLLEN m_iParamIdx[ParamCount > 0 ? ParamCount : 1];
    SQLLEN m_iColumnIdx[ColumnCount > 0 ? ColumnCount : 1];

    uint32 m_iParamFlag;
    uint32 m_iColumnFlag;
};

