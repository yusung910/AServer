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
namespace SP
{
    class InsertAccount;
    class GetAccount;
    class InsertChampion;
    class GetChampionList;
    class GetChampionInfo;
}

struct FInsertAccount
{
    using SPType = SP::InsertAccount;
    // truncated to fit the buffer, always null terminated
    void SetAccountStr(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szAccountStr) - 1);
        ::wmemcpy(m_szAccountStr, sv.data(), len);
        m_szAccountStr[len] = L'\0';
    }
    const WCHAR* GetAccountStr() const { return m_szAccountStr; }
    // truncated to fit the buffer, always null terminated
    void SetAccountPass(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szAccountPass) - 1);
        ::wmemcpy(m_szAccountPass, sv.data(), len);
        m_szAccountPass[len] = L'\0';
    }
    const WCHAR* GetAccountPass() const { return m_szAccountPass; }
    // truncated to fit the buffer, always null terminated
    void SetIPAddress(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szIPAddress) - 1);
        ::wmemcpy(m_szIPAddress, sv.data(), len);
        m_szIPAddress[len] = L'\0';
    }
    const WCHAR* GetIPAddress() const { return m_szIPAddress; }
    WCHAR m_szAccountStr[41] = {};
    WCHAR m_szAccountPass[256] = {};
    int32 m_iAccountStatus = 0;
    int32 m_iAccountType = 0;
    int32 m_iLoginPlatformType = 0;
    int32 m_iClientType = 0;
    int32 m_iAppVersion = 0;
    int32 m_iBuildType = 0;
    int32 m_iConnectServerID = 0;
    WCHAR m_szIPAddress[46] = {};
    OUT int64 m_i64AccountSeq = 0;
};

struct FGetAccount
{
    using SPType = SP::GetAccount;
    // truncated to fit the buffer, always null terminated
    void SetAccountPass(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szAccountPass) - 1);
        ::wmemcpy(m_szAccountPass, sv.data(), len);
        m_szAccountPass[len] = L'\0';
    }
    const WCHAR* GetAccountPass() const { return m_szAccountPass; }
    // truncated to fit the buffer, always null terminated
    void SetAccountStr(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szAccountStr) - 1);
        ::wmemcpy(m_szAccountStr, sv.data(), len);
        m_szAccountStr[len] = L'\0';
    }
    const WCHAR* GetAccountStr() const { return m_szAccountStr; }
    // truncated to fit the buffer, always null terminated
    void SetIPAddress(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szIPAddress) - 1);
        ::wmemcpy(m_szIPAddress, sv.data(), len);
        m_szIPAddress[len] = L'\0';
    }
    const WCHAR* GetIPAddress() const { return m_szIPAddress; }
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
    WCHAR m_szAccountPass[256] = {};
    OUT int64 m_i64AccountSeq = 0;
    OUT WCHAR m_szAccountStr[41] = {};
    OUT int32 m_iAccountStatus = 0;
    OUT int32 m_iAccountType = 0;
    OUT int32 m_iLoginPlatformType = 0;
    OUT int32 m_iClientType = 0;
    OUT int32 m_iAppVersion = 0;
    OUT int32 m_iBuildType = 0;
    OUT int32 m_iConnectServerID = 0;
    OUT WCHAR m_szIPAddress[46] = {};
    OUT TIMESTAMP_STRUCT m_cCreateDate = {};
    OUT TIMESTAMP_STRUCT m_cUpdateDate = {};
};

struct FInsertChampion
{
    using SPType = SP::InsertChampion;
    // truncated to fit the buffer, always null terminated
    void SetChampionName(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szChampionName) - 1);
        ::wmemcpy(m_szChampionName, sv.data(), len);
        m_szChampionName[len] = L'\0';
    }
    const WCHAR* GetChampionName() const { return m_szChampionName; }
    int64 m_i64AccountSeq = 0;
    OUT int64 m_i64ChampionSeq = 0;
    OUT WCHAR m_szChampionName[41] = {};
    OUT int32 m_iChampionType = 0;
    OUT int32 m_iStrength = 0;
    OUT int32 m_iDexterity = 0;
    OUT int32 m_iIntelligence = 0;
    OUT int32 m_iVitality = 0;
    OUT float m_fPosX = 0;
    OUT float m_fPosY = 0;
    OUT float m_fPosZ = 0;
    OUT float m_fPosYaw = 0;
};

struct FGetChampionList
{
    using SPType = SP::GetChampionList;
    // truncated to fit the buffer, always null terminated
    void SetChampionName(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szChampionName) - 1);
        ::wmemcpy(m_szChampionName, sv.data(), len);
        m_szChampionName[len] = L'\0';
    }
    const WCHAR* GetChampionName() const { return m_szChampionName; }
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
    int64 m_i64AccountSeq = 0;
    OUT int64 m_i64ChampionSeq = 0;
    OUT WCHAR m_szChampionName[41] = {};
    OUT int32 m_iChampionType = 0;
    OUT int32 m_iStrength = 0;
    OUT int32 m_iDexterity = 0;
    OUT int32 m_iIntelligence = 0;
    OUT int32 m_iVitality = 0;
    OUT float m_fPosX = 0;
    OUT float m_fPosY = 0;
    OUT float m_fPosZ = 0;
    OUT float m_fPosYaw = 0;
    OUT TIMESTAMP_STRUCT m_cCreateDate = {};
    OUT TIMESTAMP_STRUCT m_cUpdateDate = {};
};

struct FGetChampionInfo
{
    using SPType = SP::GetChampionInfo;
    // truncated to fit the buffer, always null terminated
    void SetChampionName(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof(m_szChampionName) - 1);
        ::wmemcpy(m_szChampionName, sv.data(), len);
        m_szChampionName[len] = L'\0';
    }
    const WCHAR* GetChampionName() const { return m_szChampionName; }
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
    int64 m_i64AccountSeq = 0;
    OUT int64 m_i64ChampionSeq = 0;
    OUT WCHAR m_szChampionName[41] = {};
    OUT int32 m_iChampionType = 0;
    OUT int32 m_iStrength = 0;
    OUT int32 m_iDexterity = 0;
    OUT int32 m_iIntelligence = 0;
    OUT int32 m_iVitality = 0;
    OUT TIMESTAMP_STRUCT m_cCreateDate = {};
    OUT TIMESTAMP_STRUCT m_cUpdateDate = {};
    OUT float m_fPosX = 0;
    OUT float m_fPosY = 0;
    OUT float m_fPosZ = 0;
    OUT float m_fPosYaw = 0;
};



namespace SP
{
    
    class InsertAccount : public DBBind<10,1>
    {
    public:
    using RowType = FInsertAccount;
    	InsertAccount(DBConnection& conn) : DBBind(conn, L"{CALL dbo.spInsertAccount(?,?,?,?,?,?,?,?,?,?)}") { }
    	template<int32 N> void In_AccountStr(WCHAR(&v)[N]) { BindParam(0, v); };
    	template<int32 N> void In_AccountStr(const WCHAR(&v)[N]) { BindParam(0, v); };
    	void In_AccountStr(WCHAR* v, int32 count) { BindParam(0, v, count); };
    	void In_AccountStr(const WCHAR* v, int32 count) { BindParam(0, v, count); };
    	template<int32 N> void In_AccountPass(WCHAR(&v)[N]) { BindParam(1, v); };
    	template<int32 N> void In_AccountPass(const WCHAR(&v)[N]) { BindParam(1, v); };
    	void In_AccountPass(WCHAR* v, int32 count) { BindParam(1, v, count); };
    	void In_AccountPass(const WCHAR* v, int32 count) { BindParam(1, v, count); };
    	void In_AccountStatus(int32& v) { BindParam(2, v); };
    	void In_AccountStatus(int32&& v) { _accountStatus = std::move(v); BindParam(2, _accountStatus); };
    	void In_AccountType(int32& v) { BindParam(3, v); };
    	void In_AccountType(int32&& v) { _accountType = std::move(v); BindParam(3, _accountType); };
    	void In_LoginPlatformType(int32& v) { BindParam(4, v); };
    	void In_LoginPlatformType(int32&& v) { _loginPlatformType = std::move(v); BindParam(4, _loginPlatformType); };
    	void In_ClientType(int32& v) { BindParam(5, v); };
    	void In_ClientType(int32&& v) { _clientType = std::move(v); BindParam(5, _clientType); };
    	void In_AppVersion(int32& v) { BindParam(6, v); };
    	void In_AppVersion(int32&& v) { _appVersion = std::move(v); BindParam(6, _appVersion); };
    	void In_BuildType(int32& v) { BindParam(7, v); };
    	void In_BuildType(int32&& v) { _buildType = std::move(v); BindParam(7, _buildType); };
    	void In_ConnectServerID(int32& v) { BindParam(8, v); };
    	void In_ConnectServerID(int32&& v) { _connectServerID = std::move(v); BindParam(8, _connectServerID); };
    	template<int32 N> void In_IPAddress(WCHAR(&v)[N]) { BindParam(9, v); };
    	template<int32 N> void In_IPAddress(const WCHAR(&v)[N]) { BindParam(9, v); };
    	void In_IPAddress(WCHAR* v, int32 count) { BindParam(9, v, count); };
    	void In_IPAddress(const WCHAR* v, int32 count) { BindParam(9, v, count); };
    	void Out_AccountSeq(OUT int64& v) { BindCol(0, v); };

    	// bind every param from struct (struct must stay alive until Execute)
    	void In_Row(FInsertAccount& row)
    	{
    		BindParam(0, row.m_szAccountStr);
    		BindParam(1, row.m_szAccountPass);
    		BindParam(2, row.m_iAccountStatus);
    		BindParam(3, row.m_iAccountType);
    		BindParam(4, row.m_iLoginPlatformType);
    		BindParam(5, row.m_iClientType);
    		BindParam(6, row.m_iAppVersion);
    		BindParam(7, row.m_iBuildType);
    		BindParam(8, row.m_iConnectServerID);
    		BindParam(9, row.m_szIPAddress);
    	}

    	// bind every result column to struct (filled on Fetch)
    	void Out_Row(OUT FInsertAccount& row)
    	{
    		BindCol(0, row.m_i64AccountSeq);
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

    class GetAccount : public DBBind<2,12>
    {
    public:
    using RowType = FGetAccount;
    	GetAccount(DBConnection& conn) : DBBind(conn, L"{CALL dbo.spGetAccount(?,?)}") { }
    	template<int32 N> void In_AccountStr(WCHAR(&v)[N]) { BindParam(0, v); };
    	template<int32 N> void In_AccountStr(const WCHAR(&v)[N]) { BindParam(0, v); };
    	void In_AccountStr(WCHAR* v, int32 count) { BindParam(0, v, count); };
    	void In_AccountStr(const WCHAR* v, int32 count) { BindParam(0, v, count); };
    	template<int32 N> void In_AccountPass(WCHAR(&v)[N]) { BindParam(1, v); };
    	template<int32 N> void In_AccountPass(const WCHAR(&v)[N]) { BindParam(1, v); };
    	void In_AccountPass(WCHAR* v, int32 count) { BindParam(1, v, count); };
    	void In_AccountPass(const WCHAR* v, int32 count) { BindParam(1, v, count); };
    	void Out_AccountSeq(OUT int64& v) { BindCol(0, v); };
    	template<int32 N> void Out_AccountStr(OUT WCHAR(&v)[N]) { BindCol(1, v); };
    	void Out_AccountStatus(OUT int32& v) { BindCol(2, v); };
    	void Out_AccountType(OUT int32& v) { BindCol(3, v); };
    	void Out_LoginPlatformType(OUT int32& v) { BindCol(4, v); };
    	void Out_ClientType(OUT int32& v) { BindCol(5, v); };
    	void Out_AppVersion(OUT int32& v) { BindCol(6, v); };
    	void Out_BuildType(OUT int32& v) { BindCol(7, v); };
    	void Out_ConnectServerID(OUT int32& v) { BindCol(8, v); };
    	template<int32 N> void Out_IPAddress(OUT WCHAR(&v)[N]) { BindCol(9, v); };
    	void Out_CreateDate(OUT TIMESTAMP_STRUCT& v) { BindCol(10, v); };
    	void Out_UpdateDate(OUT TIMESTAMP_STRUCT& v) { BindCol(11, v); };

    	// bind every param from struct (struct must stay alive until Execute)
    	void In_Row(FGetAccount& row)
    	{
    		BindParam(0, row.m_szAccountStr);
    		BindParam(1, row.m_szAccountPass);
    	}

    	// bind every result column to struct (filled on Fetch)
    	void Out_Row(OUT FGetAccount& row)
    	{
    		BindCol(0, row.m_i64AccountSeq);
    		BindCol(1, row.m_szAccountStr);
    		BindCol(2, row.m_iAccountStatus);
    		BindCol(3, row.m_iAccountType);
    		BindCol(4, row.m_iLoginPlatformType);
    		BindCol(5, row.m_iClientType);
    		BindCol(6, row.m_iAppVersion);
    		BindCol(7, row.m_iBuildType);
    		BindCol(8, row.m_iConnectServerID);
    		BindCol(9, row.m_szIPAddress);
    		BindCol(10, row.m_cCreateDate);
    		BindCol(11, row.m_cUpdateDate);
    	}

    private:
    };

    class InsertChampion : public DBBind<3,11>
    {
    public:
    using RowType = FInsertChampion;
    	InsertChampion(DBConnection& conn) : DBBind(conn, L"{CALL dbo.spInsertChampion(?,?,?)}") { }
    	void In_AccountSeq(int64& v) { BindParam(0, v); };
    	void In_AccountSeq(int64&& v) { _accountSeq = std::move(v); BindParam(0, _accountSeq); };
    	template<int32 N> void In_ChampionName(WCHAR(&v)[N]) { BindParam(1, v); };
    	template<int32 N> void In_ChampionName(const WCHAR(&v)[N]) { BindParam(1, v); };
    	void In_ChampionName(WCHAR* v, int32 count) { BindParam(1, v, count); };
    	void In_ChampionName(const WCHAR* v, int32 count) { BindParam(1, v, count); };
    	void In_ChampionType(int32& v) { BindParam(2, v); };
    	void In_ChampionType(int32&& v) { _championType = std::move(v); BindParam(2, _championType); };
    	void Out_ChampionSeq(OUT int64& v) { BindCol(0, v); };
    	template<int32 N> void Out_ChampionName(OUT WCHAR(&v)[N]) { BindCol(1, v); };
    	void Out_ChampionType(OUT int32& v) { BindCol(2, v); };
    	void Out_Strength(OUT int32& v) { BindCol(3, v); };
    	void Out_Dexterity(OUT int32& v) { BindCol(4, v); };
    	void Out_Intelligence(OUT int32& v) { BindCol(5, v); };
    	void Out_Vitality(OUT int32& v) { BindCol(6, v); };
    	void Out_PosX(OUT float& v) { BindCol(7, v); };
    	void Out_PosY(OUT float& v) { BindCol(8, v); };
    	void Out_PosZ(OUT float& v) { BindCol(9, v); };
    	void Out_PosYaw(OUT float& v) { BindCol(10, v); };

    	// bind every param from struct (struct must stay alive until Execute)
    	void In_Row(FInsertChampion& row)
    	{
    		BindParam(0, row.m_i64AccountSeq);
    		BindParam(1, row.m_szChampionName);
    		BindParam(2, row.m_iChampionType);
    	}

    	// bind every result column to struct (filled on Fetch)
    	void Out_Row(OUT FInsertChampion& row)
    	{
    		BindCol(0, row.m_i64ChampionSeq);
    		BindCol(1, row.m_szChampionName);
    		BindCol(2, row.m_iChampionType);
    		BindCol(3, row.m_iStrength);
    		BindCol(4, row.m_iDexterity);
    		BindCol(5, row.m_iIntelligence);
    		BindCol(6, row.m_iVitality);
    		BindCol(7, row.m_fPosX);
    		BindCol(8, row.m_fPosY);
    		BindCol(9, row.m_fPosZ);
    		BindCol(10, row.m_fPosYaw);
    	}

    private:
    	int64 _accountSeq = {};
    	int32 _championType = {};
    };

    class GetChampionList : public DBBind<1,13>
    {
    public:
    using RowType = FGetChampionList;
    	GetChampionList(DBConnection& conn) : DBBind(conn, L"{CALL dbo.spGetChampionList(?)}") { }
    	void In_AccountSeq(int64& v) { BindParam(0, v); };
    	void In_AccountSeq(int64&& v) { _accountSeq = std::move(v); BindParam(0, _accountSeq); };
    	void Out_ChampionSeq(OUT int64& v) { BindCol(0, v); };
    	template<int32 N> void Out_ChampionName(OUT WCHAR(&v)[N]) { BindCol(1, v); };
    	void Out_ChampionType(OUT int32& v) { BindCol(2, v); };
    	void Out_Strength(OUT int32& v) { BindCol(3, v); };
    	void Out_Dexterity(OUT int32& v) { BindCol(4, v); };
    	void Out_Intelligence(OUT int32& v) { BindCol(5, v); };
    	void Out_Vitality(OUT int32& v) { BindCol(6, v); };
    	void Out_PosX(OUT float& v) { BindCol(7, v); };
    	void Out_PosY(OUT float& v) { BindCol(8, v); };
    	void Out_PosZ(OUT float& v) { BindCol(9, v); };
    	void Out_PosYaw(OUT float& v) { BindCol(10, v); };
    	void Out_CreateDate(OUT TIMESTAMP_STRUCT& v) { BindCol(11, v); };
    	void Out_UpdateDate(OUT TIMESTAMP_STRUCT& v) { BindCol(12, v); };

    	// bind every param from struct (struct must stay alive until Execute)
    	void In_Row(FGetChampionList& row)
    	{
    		BindParam(0, row.m_i64AccountSeq);
    	}

    	// bind every result column to struct (filled on Fetch)
    	void Out_Row(OUT FGetChampionList& row)
    	{
    		BindCol(0, row.m_i64ChampionSeq);
    		BindCol(1, row.m_szChampionName);
    		BindCol(2, row.m_iChampionType);
    		BindCol(3, row.m_iStrength);
    		BindCol(4, row.m_iDexterity);
    		BindCol(5, row.m_iIntelligence);
    		BindCol(6, row.m_iVitality);
    		BindCol(7, row.m_fPosX);
    		BindCol(8, row.m_fPosY);
    		BindCol(9, row.m_fPosZ);
    		BindCol(10, row.m_fPosYaw);
    		BindCol(11, row.m_cCreateDate);
    		BindCol(12, row.m_cUpdateDate);
    	}

    private:
    	int64 _accountSeq = {};
    };

    class GetChampionInfo : public DBBind<2,13>
    {
    public:
    using RowType = FGetChampionInfo;
    	GetChampionInfo(DBConnection& conn) : DBBind(conn, L"{CALL dbo.spGetChampionInfo(?,?)}") { }
    	void In_AccountSeq(int64& v) { BindParam(0, v); };
    	void In_AccountSeq(int64&& v) { _accountSeq = std::move(v); BindParam(0, _accountSeq); };
    	void In_ChampionSeq(int64& v) { BindParam(1, v); };
    	void In_ChampionSeq(int64&& v) { _championSeq = std::move(v); BindParam(1, _championSeq); };
    	void Out_ChampionSeq(OUT int64& v) { BindCol(0, v); };
    	template<int32 N> void Out_ChampionName(OUT WCHAR(&v)[N]) { BindCol(1, v); };
    	void Out_ChampionType(OUT int32& v) { BindCol(2, v); };
    	void Out_Strength(OUT int32& v) { BindCol(3, v); };
    	void Out_Dexterity(OUT int32& v) { BindCol(4, v); };
    	void Out_Intelligence(OUT int32& v) { BindCol(5, v); };
    	void Out_Vitality(OUT int32& v) { BindCol(6, v); };
    	void Out_CreateDate(OUT TIMESTAMP_STRUCT& v) { BindCol(7, v); };
    	void Out_UpdateDate(OUT TIMESTAMP_STRUCT& v) { BindCol(8, v); };
    	void Out_PosX(OUT float& v) { BindCol(9, v); };
    	void Out_PosY(OUT float& v) { BindCol(10, v); };
    	void Out_PosZ(OUT float& v) { BindCol(11, v); };
    	void Out_PosYaw(OUT float& v) { BindCol(12, v); };

    	// bind every param from struct (struct must stay alive until Execute)
    	void In_Row(FGetChampionInfo& row)
    	{
    		BindParam(0, row.m_i64AccountSeq);
    		BindParam(1, row.m_i64ChampionSeq);
    	}

    	// bind every result column to struct (filled on Fetch)
    	void Out_Row(OUT FGetChampionInfo& row)
    	{
    		BindCol(0, row.m_i64ChampionSeq);
    		BindCol(1, row.m_szChampionName);
    		BindCol(2, row.m_iChampionType);
    		BindCol(3, row.m_iStrength);
    		BindCol(4, row.m_iDexterity);
    		BindCol(5, row.m_iIntelligence);
    		BindCol(6, row.m_iVitality);
    		BindCol(7, row.m_cCreateDate);
    		BindCol(8, row.m_cUpdateDate);
    		BindCol(9, row.m_fPosX);
    		BindCol(10, row.m_fPosY);
    		BindCol(11, row.m_fPosZ);
    		BindCol(12, row.m_fPosYaw);
    	}

    private:
    	int64 _accountSeq = {};
    	int64 _championSeq = {};
    };


     
};