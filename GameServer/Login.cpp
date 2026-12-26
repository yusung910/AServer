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

    DBRow<SP::GetAccount> cRow;
    cRow.SetAccountStr(StringUtils::ToUtf8(cPkt.accountstr()));
    cRow.SetAccountPass(StringUtils::ToUtf8(cPkt.accountpass()));

    uint64 ui64SessionID = pPlayerSession->GetSessionID();

    if (pPlayerSession->TryBeginLogin())
    {
        if (RequestDB<SP::GetAccount>(DBType::Account, pPlayerSession, cRow, &Login::OnGetAccountResult, ui64SessionID) == false)
            SendLoginAck(ui64SessionID, false, 0, nullptr);
    }

}

void Login::OnGetAccountResult(bool bIsSuccess, DBRow<SP::GetAccount>& cRow, uint64 i64SessionID)
{
    auto pPlayerSession = g_pSessionManager->Find(i64SessionID);
    if (pPlayerSession == nullptr)
        return;

    if (bIsSuccess == false)
    {
        DBRow<SP::InsertAccount> cInsertRow;
        cInsertRow.SetAccountStr(cRow.GetAccountStr());
        cInsertRow.SetAccountPass(cRow.GetAccountPass());
        if (RequestDB<SP::InsertAccount>(DBType::Account, pPlayerSession, std::move(cInsertRow), &Login::OnInsertAccountResult, i64SessionID) == false)
        {
            SendLoginAck(i64SessionID, false, 0, nullptr);
        }
        return;
    }

    SendLoginAck(i64SessionID, true, cRow.m_i64AccountSeq, cRow.GetAccountStr());
}

void Login::OnInsertAccountResult(bool bIsSuccess, DBRow<SP::InsertAccount>& cRow, uint64 i64SessionID)
{
    SendLoginAck(i64SessionID, bIsSuccess, cRow.m_i64Identity, cRow.GetAccountStr());
}

void Login::SendLoginAck(uint64 i64SessionID, bool bIsSuccess, int64 i64AccountSeq, const WCHAR* szAccountName)
{
    auto pcSession = g_pSessionManager->Find(i64SessionID);
    if (pcSession == nullptr)
        return;

    if (bIsSuccess)
    {
        //로그인이 됐으면 생성된 캐릭터가 있으면 반환한다.
        pcSession->CompleteLogin(i64AccountSeq);
        g_pLobby->DoAsync([i64SessionID]() {g_pLobby->RequestChampionList(i64SessionID); });
        return;
    }

    //로그인 실패할 때
    Protocol::SCLoginAck cPkt;
    cPkt.set_issuccess(bIsSuccess);
    auto pcAccountInfo = cPkt.mutable_accountinfo();
    pcAccountInfo->set_accountseq(i64AccountSeq);

    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cPkt);
    g_pSessionManager->Send(i64SessionID, pSendBuffer);

    pcSession->FailLogin();
}