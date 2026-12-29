#pragma once
#include "TaskQueue.h"

class DBConnection;

class Login : public TaskQueue
{
public:
    void OnCSLoginReq(const PlayerSessionRef& pPlayerSession, Protocol::CSLoginReq cPkt);

private:
    void OnGetAccountResult(bool bIsSuccess, const PlayerSessionRef& pSession, FGetAccount& cParam, FGetAccount* cRow);
    void OnInsertAccountResult(bool bIsSuccess, const PlayerSessionRef& pSession, FInsertAccount& cParam, FInsertAccount* cRow);

    void SendLoginAck(const PlayerSessionRef& pSession, bool bIsSuccess, uint64 i64AccountSeq);
    
private:

};

extern LoginRef g_pLogin;