#pragma once
#include "TaskQueue.h"

class DBConnection;

class Login : public TaskQueue
{
public:
    void OnCSLoginReq(const PlayerSessionRef& pPlayerSession, Protocol::CSLoginReq cPkt);

private:
    void OnGetAccountResult(bool bIsSuccess, DBRow<SP::GetAccount>& cRow, uint64 i64SessionID);
    void OnInsertAccountResult(bool bIsSuccess, DBRow<SP::InsertAccount>& cRow, uint64 i64SessionID);

    void SendLoginAck(uint64 i64SessionID, bool bIsSuccess, int64 i64AccountSeq, const WCHAR* szAccountID);
    
private:

};

extern LoginRef g_pLogin;