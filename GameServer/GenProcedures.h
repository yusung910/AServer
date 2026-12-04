#pragma once
#include "Types.h"
#include <windows.h>
#include "DBBind.h"

/*------------------------------------------------------------
    DBRow : table columns as struct (generated from <Table>)
     - fill the struct and pass it with In_Row / Out_Row
-------------------------------------------------------------*/
namespace DBRow
{
    struct Account
    {
        int32 m_iAccountSeq = 0;
        WCHAR m_szAccountID[256] = {};
        int32 m_iAccountStatus = 0;
        int32 m_iAccountType = 0;
        int32 m_iLoginPlatformType = 0;
        int32 m_iClientType = 0;
        int32 m_iAppVersion = 0;
        int32 m_iBuildType = 0;
        int32 m_iConnectServerID = 0;
        int32 m_iIPAddress32 = 0;
        TIMESTAMP_STRUCT m_cCreateDate = {};
        TIMESTAMP_STRUCT m_cUpdateDate = {};
    };

};

namespace SP
{
	
    class InsertAccount : public DBBind<9,1>
    {
    public:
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
    	void In_IPAddress32(int32& v) { BindParam(8, v); };
    	void In_IPAddress32(int32&& v) { _iPAddress32 = std::move(v); BindParam(8, _iPAddress32); };
    	void Out_Identity(OUT int64& v) { BindCol(0, v); };

    	// bind every param from struct (struct must stay alive until Execute)
    	void In_Row(DBRow::Account& row)
    	{
    		BindParam(0, row.m_szAccountID);
    		BindParam(1, row.m_iAccountStatus);
    		BindParam(2, row.m_iAccountType);
    		BindParam(3, row.m_iLoginPlatformType);
    		BindParam(4, row.m_iClientType);
    		BindParam(5, row.m_iAppVersion);
    		BindParam(6, row.m_iBuildType);
    		BindParam(7, row.m_iConnectServerID);
    		BindParam(8, row.m_iIPAddress32);
    	}

    private:
    	int32 _accountStatus = {};
    	int32 _accountType = {};
    	int32 _loginPlatformType = {};
    	int32 _clientType = {};
    	int32 _appVersion = {};
    	int32 _buildType = {};
    	int32 _connectServerID = {};
    	int32 _iPAddress32 = {};
    };

    class GetAccount : public DBBind<1,12>
    {
    public:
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
    	void In_Row(DBRow::Account& row)
    	{
    		BindParam(0, row.m_szAccountID);
    	}

    	// bind every result column to struct (filled on Fetch)
    	void Out_Row(OUT DBRow::Account& row)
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