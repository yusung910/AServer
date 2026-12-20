#pragma once
#include "TaskQueue.h"

class DBConnection;

class Login : public TaskQueue
{
public:
    void OnCSLoginReq(uint64 i64SessionID, Protocol::CSLoginReq cPkt);
    void RemoveSession(uint64 i64SessionID);

private:
    void OnGetAccountResult(bool bIsSuccess, DBRow<SP::GetAccount>& cRow, uint64 i64SessionID);
    void OnInsertAccountResult(bool bIsSuccess, DBRow<SP::InsertAccount>& cRow, uint64 i64SessionID);

    void SendLoginAck(uint64 i64SessionID, bool bIsSuccess, int64 i64AccountSeq, const WCHAR* szAccountID);
    void SendChampionList(bool bIsSuccess, Vector<DBRow<SP::GetChampions>>& cRows, uint64 i64SessionID, uint64 i64AccountSeq);
private:
    //<sessionID>
    Set<uint64> m_setLoggingIn;
};

extern LoginRef g_pLogin;