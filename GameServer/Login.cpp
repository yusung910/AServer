#include "pch.h"
#include "PC.h"
#include "Login.h"
#include "Lobby.h"
#include "PlayerSessionManager.h"
#include "ClientPacketHandler.h"

LoginRef g_pLogin = nullptr;

void Login::OnCSLoginReq(uint64 i64SessionID, String strAccountID)
{
    if (m_setLoggingIn.insert(i64SessionID).second == false)
        return;

    DBRow<SP::GetAccount> cRow;
    cRow.SetAccountID(strAccountID);

    RequestDB<SP::GetAccount>(DBType::Account, i64SessionID, cRow, &Login::OnGetAccountResult, i64SessionID);
}

void Login::OnGetAccountResult(bool bIsSuccess, DBRow<SP::GetAccount>& cRow, uint64 i64SessionID)
{
    if (bIsSuccess == false)
    {
        DBRow<SP::InsertAccount> cInsertRow;
        cInsertRow.SetAccountID(cRow.GetAccountID());

        if (RequestDB<SP::InsertAccount>(DBType::Account, i64SessionID, std::move(cInsertRow), &Login::OnInsertAccountResult, i64SessionID) == false)
        {
            SendLoginAck(i64SessionID, false, 0, nullptr);
        }
        return;
    }

    SendLoginAck(i64SessionID, true, cRow.m_iAccountSeq, cRow.GetAccountID());
}

void Login::OnInsertAccountResult(bool bIsSuccess, DBRow<SP::InsertAccount>& cRow, uint64 i64SessionID)
{
    SendLoginAck(i64SessionID, bIsSuccess, cRow.m_i64Identity, cRow.GetAccountID());
}

void Login::SendLoginAck(uint64 i64SessionID, bool bIsSuccess, int64 i64AccountSeq, const WCHAR* szAccountName)
{
    Protocol::SCLoginAck cPkt;
    cPkt.set_issuccess(bIsSuccess);

    if (bIsSuccess)
    {
        auto strAccountName = StringUtils::ToUtf8(szAccountName);
        auto pPlayerInfo = cPkt.mutable_playerinfo();
        pPlayerInfo->set_id(i64AccountSeq);
        pPlayerInfo->set_name(strAccountName); // szAccountID
        pPlayerInfo->set_type(Protocol::PlayerType::DUMMY);


        PCRef pcPlayer = MakeShared<PC>();
        pcPlayer->m_ePlayerType = Protocol::PlayerType::DUMMY;
        pcPlayer->m_iAccountId = i64AccountSeq;
        pcPlayer->m_iSessionID = i64SessionID;
        pcPlayer->m_pSession = g_pSessionManager->Find(i64SessionID);
        pcPlayer->m_strCharacterName = strAccountName;

        g_pLobby->DoAsync([pcPlayer]() {g_pLobby->Enter(pcPlayer); });
    }

    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cPkt);
    g_pSessionManager->Send(i64SessionID, pSendBuffer);

    m_setLoggingIn.erase(i64SessionID);
}
