#include "pch.h"
#include "PC.h"
#include "Login.h"
#include "Lobby.h"
#include "PlayerSessionManager.h"
#include "ClientPacketHandler.h"
#include "PlayerSession.h"

LoginRef g_pLogin = nullptr;

void Login::OnCSLoginReq(const PlayerSessionRef& pPlayerSession, Protocol::CSLoginReq cPkt)
{
    if (pPlayerSession == nullptr)
        return;

    FGetAccount cParam;
    cParam.SetAccountStr(StringUtils::ToUtf8(cPkt.accountstr()));
    cParam.SetAccountPass(StringUtils::ToUtf8(cPkt.accountpass()));

    uint64 ui64SessionID = pPlayerSession->GetSessionID();

    if (pPlayerSession->TryBeginLogin())
    {
        if (RequestDB<FGetAccount>(DBType::Account, pPlayerSession, cParam, &Login::OnGetAccountResult) == false)
            SendLoginAck(pPlayerSession, false, 0);
    }

}

void Login::OnGetAccountResult(bool bIsSuccess, const PlayerSessionRef& pSession, FGetAccount& cParam, FGetAccount* cRow)
{
    if (bIsSuccess == false)
    {
        SendLoginAck(pSession, false, 0);
        return;
    }

    if (cRow == nullptr)
    {
        FInsertAccount cInsertParam;
        cInsertParam.SetAccountStr(cParam.GetAccountStr());
        cInsertParam.SetAccountPass(cParam.GetAccountPass());
        if (RequestDB<FInsertAccount>(DBType::Account, pSession, cInsertParam, &Login::OnInsertAccountResult) == false)
        {
            SendLoginAck(pSession, false, 0);
        }
        return;
    }

    SendLoginAck(pSession, true, cRow->m_i64AccountSeq);
}

void Login::OnInsertAccountResult(bool bIsSuccess, const PlayerSessionRef& pSession, FInsertAccount& cParam, FInsertAccount* cRow)
{
    const bool bIsCreated = bIsSuccess && cRow != nullptr;
    auto i64AccountSeq = ((bIsCreated) ? cRow->m_i64AccountSeq : 0);
    SendLoginAck(pSession, bIsCreated, i64AccountSeq);
}

void Login::SendLoginAck(const PlayerSessionRef& pSession, bool bIsSuccess, uint64 i64AccountSeq)
{
    if (pSession == nullptr)
        return;

    if (bIsSuccess)
    {
        //로그인이 됐으면 생성된 캐릭터가 있으면 반환한다.
        pSession->CompleteLogin(i64AccountSeq);
        g_pLobby->DoAsync([pSession]() {g_pLobby->RequestChampionList(pSession); });
        return;
    }

    //로그인 실패할 때
    Protocol::SCLoginAck cPkt;
    cPkt.set_issuccess(bIsSuccess);
    auto pcAccountInfo = cPkt.mutable_accountinfo();
    pcAccountInfo->set_accountseq(i64AccountSeq);

    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cPkt);
    pSession->Send(pSendBuffer);
    
    pSession->FailLogin();
}