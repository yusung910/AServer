#pragma once
#include "Types.h"
#include <windows.h>
#include "DBBind.h"
#include <algorithm>
#include <cwchar>
#include <string_view>

/*------------------------------------------------------------
    F<ProcName> : ONE struct per procedure (params + result columns)
     - spInsertAccount -> FInsertAccount, spGetAccount -> FGetAccount
     - params bound with In_Row, result columns with Out_Row
     - result (out) members are marked OUT
     - param / result column with the same name share one member
     - string / datetime members have Set<Column> / Get<Column>
     - datetime to string : ToString(row.GetCreateDate(), L"%Y-%m-%d") (DBBind.h)
-------------------------------------------------------------*/
struct FInsertAccount
{
    // truncated to fit the buffer, always null terminated
    void SetAccountID(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szAccountID) - 1);
        ::wmemcpy(m_szAccountID, sv.data(), len);
        m_szAccountID[len] = L'\0';
    }
    const WCHAR* GetAccountID() const { return m_szAccountID; }
    // truncated to fit the buffer, always null terminated
    void SetIPAddress(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szIPAddress) - 1);
        ::wmemcpy(m_szIPAddress, sv.data(), len);
        m_szIPAddress[len] = L'\0';
    }
    const WCHAR* GetIPAddress() const { return m_szIPAddress; }
    WCHAR m_szAccountID[256] = {};
    int32 m_iAccountStatus = 0;
    int32 m_iAccountType = 0;
    int32 m_iLoginPlatformType = 0;
    int32 m_iClientType = 0;
    int32 m_iAppVersion = 0;
    int32 m_iBuildType = 0;
    int32 m_iConnectServerID = 0;
    WCHAR m_szIPAddress[46] = {};
    OUT int64 m_i64Identity = 0;
};

struct FGetAccount
{
    // truncated to fit the buffer, always null terminated
    void SetAccountID(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szAccountID) - 1);
        ::wmemcpy(m_szAccountID, sv.data(), len);
        m_szAccountID[len] = L'\0';
    }
    const WCHAR* GetAccountID() const { return m_szAccountID; }
    void SetCreateDate(const TIMESTAMP_STRUCT& v) { m_cCreateDate = v; }
    void SetCreateDate(const SYSTEMTIME& st)
    {
        m_cCreateDate.year = static_cast<SQLSMALLINT>(st.wYear);
        m_cCreateDate.month = st.wMonth;
        m_cCreateDate.day = st.wDay;
        m_cCreateDate.hour = st.wHour;
        m_cCreateDate.minute = st.wMinute;
        m_cCreateDate.second = st.wSecond;
        m_cCreateDate.fraction = static_cast<SQLUINTEGER>(st.wMilliseconds) * 1000000;   // ns
    }
    const TIMESTAMP_STRUCT& GetCreateDate() const { return m_cCreateDate; }
    void GetCreateDate(OUT SYSTEMTIME& st) const
    {
        st = {};
        st.wYear = static_cast<WORD>(m_cCreateDate.year);
        st.wMonth = m_cCreateDate.month;
        st.wDay = m_cCreateDate.day;
        st.wHour = m_cCreateDate.hour;
        st.wMinute = m_cCreateDate.minute;
        st.wSecond = m_cCreateDate.second;
        st.wMilliseconds = static_cast<WORD>(m_cCreateDate.fraction / 1000000);
    }
    void SetUpdateDate(const TIMESTAMP_STRUCT& v) { m_cUpdateDate = v; }
    void SetUpdateDate(const SYSTEMTIME& st)
    {
        m_cUpdateDate.year = static_cast<SQLSMALLINT>(st.wYear);
        m_cUpdateDate.month = st.wMonth;
        m_cUpdateDate.day = st.wDay;
        m_cUpdateDate.hour = st.wHour;
        m_cUpdateDate.minute = st.wMinute;
        m_cUpdateDate.second = st.wSecond;
        m_cUpdateDate.fraction = static_cast<SQLUINTEGER>(st.wMilliseconds) * 1000000;   // ns
    }
    const TIMESTAMP_STRUCT& GetUpdateDate() const { return m_cUpdateDate; }
    void GetUpdateDate(OUT SYSTEMTIME& st) const
    {
        st = {};
        st.wYear = static_cast<WORD>(m_cUpdateDate.year);
        st.wMonth = m_cUpdateDate.month;
        st.wDay = m_cUpdateDate.day;
        st.wHour = m_cUpdateDate.hour;
        st.wMinute = m_cUpdateDate.minute;
        st.wSecond = m_cUpdateDate.second;
        st.wMilliseconds = static_cast<WORD>(m_cUpdateDate.fraction / 1000000);
    }
    OUT int32 m_iAccountSeq = 0;
    OUT WCHAR m_szAccountID[256] = {};
    OUT int32 m_iAccountStatus = 0;
    OUT int32 m_iAccountType = 0;
    OUT int32 m_iLoginPlatformType = 0;
    OUT int32 m_iClientType = 0;
    OUT int32 m_iAppVersion = 0;
    OUT int32 m_iBuildType = 0;
    OUT int32 m_iConnectServerID = 0;
    OUT int32 m_iIPAddress32 = 0;
    OUT TIMESTAMP_STRUCT m_cCreateDate = {};
    OUT TIMESTAMP_STRUCT m_cUpdateDate = {};
};


namespace SP
{
	
    class InsertAccount : public DBBind<9,1>
    {
    public:
    using RowType = FInsertAccount;
    	InsertAccount(DBConnection& conn) : DBBind(conn, L"{CALL dbo.spInsertAccount(?,?,?,?,?,?,?,?,?)}") { }
    	template<int32 N> void In_AccountID(WCHAR(&v)[N]) { BindParam(0, v); };
    	template<int32 N> void In_AccountID(const WCHAR(&v)[N]) { BindParam(0, v); };
    	void In_AccountID(WCHAR* v, int32 count) { BindParam(0, v, count); };
    	void In_AccountID(const WCHAR* v, int32 count) { BindParam(0, v, count); };
    	void In_AccountStatus(int32& v) { BindParam(1, v); };
    	void In_AccountStatus(int32&& v) { _accountStatus = std::move(v); BindParam(1, _accountStatus); };
    	void In_AccountType(int32& v) { BindParam(2, v); };
    	void In_AccountType(int32&& v) { _accountType = std::move(v); BindParam(2, _accountType); };
    	void In_LoginPlatformType(int32& v) { BindParam(3, v); };
    	void In_LoginPlatformType(int32&& v) { _loginPlatformType = std::move(v); BindParam(3, _loginPlatformType); };
    	void In_ClientType(int32& v) { BindParam(4, v); };
    	void In_ClientType(int32&& v) { _clientType = std::move(v); BindParam(4, _clientType); };
    	void In_AppVersion(int32& v) { BindParam(5, v); };
    	void In_AppVersion(int32&& v) { _appVersion = std::move(v); BindParam(5, _appVersion); };
    	void In_BuildType(int32& v) { BindParam(6, v); };
    	void In_BuildType(int32&& v) { _buildType = std::move(v); BindParam(6, _buildType); };
    	void In_ConnectServerID(int32& v) { BindParam(7, v); };
    	void In_ConnectServerID(int32&& v) { _connectServerID = std::move(v); BindParam(7, _connectServerID); };
    	template<int32 N> void In_IPAddress(WCHAR(&v)[N]) { BindParam(8, v); };
    	template<int32 N> void In_IPAddress(const WCHAR(&v)[N]) { BindParam(8, v); };
    	void In_IPAddress(WCHAR* v, int32 count) { BindParam(8, v, count); };
    	void In_IPAddress(const WCHAR* v, int32 count) { BindParam(8, v, count); };
    	void Out_Identity(OUT int64& v) { BindCol(0, v); };

    	// bind every param from struct (struct must stay alive until Execute)
    	void In_Row(FInsertAccount& row)
    	{
    		BindParam(0, row.m_szAccountID);
    		BindParam(1, row.m_iAccountStatus);
    		BindParam(2, row.m_iAccountType);
    		BindParam(3, row.m_iLoginPlatformType);
    		BindParam(4, row.m_iClientType);
    		BindParam(5, row.m_iAppVersion);
    		BindParam(6, row.m_iBuildType);
    		BindParam(7, row.m_iConnectServerID);
    		BindParam(8, row.m_szIPAddress);
    	}

    	// bind every result column to struct (filled on Fetch)
    	void Out_Row(OUT FInsertAccount& row)
    	{
    		BindCol(0, row.m_i64Identity);
    	}

    private:
    	int32 _accountStatus = {};
    	int32 _accountType = {};
    	int32 _loginPlatformType = {};
    	int32 _clientType = {};
    	int32 _appVersion = {};
    	int32 _buildType = {};
    	int32 _connectServerID = {};
    };

    class GetAccount : public DBBind<1,12>
    {
    public:
    using RowType = FGetAccount;
    	GetAccount(DBConnection& conn) : DBBind(conn, L"{CALL dbo.spGetAccount(?)}") { }
    	template<int32 N> void In_AccountID(WCHAR(&v)[N]) { BindParam(0, v); };
    	template<int32 N> void In_AccountID(const WCHAR(&v)[N]) { BindParam(0, v); };
    	void In_AccountID(WCHAR* v, int32 count) { BindParam(0, v, count); };
    	void In_AccountID(const WCHAR* v, int32 count) { BindParam(0, v, count); };
    	void Out_AccountSeq(OUT int32& v) { BindCol(0, v); };
    	template<int32 N> void Out_AccountID(OUT WCHAR(&v)[N]) { BindCol(1, v); };
    	void Out_AccountStatus(OUT int32& v) { BindCol(2, v); };
    	void Out_AccountType(OUT int32& v) { BindCol(3, v); };
    	void Out_LoginPlatformType(OUT int32& v) { BindCol(4, v); };
    	void Out_ClientType(OUT int32& v) { BindCol(5, v); };
    	void Out_AppVersion(OUT int32& v) { BindCol(6, v); };
    	void Out_BuildType(OUT int32& v) { BindCol(7, v); };
    	void Out_ConnectServerID(OUT int32& v) { BindCol(8, v); };
    	void Out_IPAddress32(OUT int32& v) { BindCol(9, v); };
    	void Out_CreateDate(OUT TIMESTAMP_STRUCT& v) { BindCol(10, v); };
    	void Out_UpdateDate(OUT TIMESTAMP_STRUCT& v) { BindCol(11, v); };

    	// bind every param from struct (struct must stay alive until Execute)
    	void In_Row(FGetAccount& row)
    	{
    		BindParam(0, row.m_szAccountID);
    	}

    	// bind every result column to struct (filled on Fetch)
    	void Out_Row(OUT FGetAccount& row)
    	{
    		BindCol(0, row.m_iAccountSeq);
    		BindCol(1, row.m_szAccountID);
    		BindCol(2, row.m_iAccountStatus);
    		BindCol(3, row.m_iAccountType);
    		BindCol(4, row.m_iLoginPlatformType);
    		BindCol(5, row.m_iClientType);
    		BindCol(6, row.m_iAppVersion);
    		BindCol(7, row.m_iBuildType);
    		BindCol(8, row.m_iConnectServerID);
    		BindCol(9, row.m_iIPAddress32);
    		BindCol(10, row.m_cCreateDate);
    		BindCol(11, row.m_cUpdateDate);
    	}

    private:
    };


     
};