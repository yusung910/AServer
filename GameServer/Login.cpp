#include "pch.h"
#include "PC.h"
#include "Login.h"
#include "Lobby.h"
#include "PlayerSessionManager.h"
#include "ClientPacketHandler.h"

LoginRef g_pLogin = nullptr;

void Login::OnCSLoginReq(uint64 i64SessionID, Protocol::CSLoginReq cPkt)
{
    if (m_setLoggingIn.insert(i64SessionID).second == false)
        return;

    DBRow<SP::GetAccount> cRow;
    cRow.SetAccountStr(StringUtils::ToUtf8(cPkt.accountstr()));
    cRow.SetAccountPass(StringUtils::ToUtf8(cPkt.accountpass()));

    RequestDB<SP::GetAccount>(DBType::Account, i64SessionID, cRow, &Login::OnGetAccountResult, i64SessionID);
}

void Login::RemoveSession(uint64 i64SessionID)
{
    auto iterSession = m_setLoggingIn.find(i64SessionID);
    if (iterSession != m_setLoggingIn.end())
    {
        m_setLoggingIn.erase(i64SessionID);
    }
}

void Login::OnGetAccountResult(bool bIsSuccess, DBRow<SP::GetAccount>& cRow, uint64 i64SessionID)
{
    if (bIsSuccess == false)
    {
        DBRow<SP::InsertAccount> cInsertRow;
        cInsertRow.SetAccountStr(cRow.GetAccountStr());
        cInsertRow.SetAccountPass(cRow.GetAccountPass());
        if (RequestDB<SP::InsertAccount>(DBType::Account, i64SessionID, std::move(cInsertRow), &Login::OnInsertAccountResult, i64SessionID) == false)
        {
            SendLoginAck(i64SessionID, false, 0, nullptr);
        }
        return;
    }

    SendLoginAck(i64SessionID, true, cRow.m_iAccountSeq, cRow.GetAccountStr());
}

void Login::OnInsertAccountResult(bool bIsSuccess, DBRow<SP::InsertAccount>& cRow, uint64 i64SessionID)
{
    SendLoginAck(i64SessionID, bIsSuccess, cRow.m_i64Identity, cRow.GetAccountStr());
}

void Login::SendLoginAck(uint64 i64SessionID, bool bIsSuccess, int64 i64AccountSeq, const WCHAR* szAccountName)
{
    if (bIsSuccess)
    {
        //로그인이 됐으면 생성된 캐릭터가 있으면 반환한다.
        DBRow<SP::GetChampions> cChampions;
        cChampions.m_iAccountSeq = i64AccountSeq;
        if (RequestDB<SP::GetChampions>(DBType::Game, i64SessionID, std::move(cChampions), &Login::SendChampionList, i64SessionID))
            return;
    }

    Protocol::SCLoginAck cPkt;
    cPkt.set_issuccess(bIsSuccess);
    auto pcAccountInfo = cPkt.mutable_accountinfo();
    pcAccountInfo->set_accountseq(i64AccountSeq);

    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cPkt);
    g_pSessionManager->Send(i64SessionID, pSendBuffer);

    RemoveSession(i64SessionID);
}

void Login::SendChampionList(bool bIsSuccess, Vector<DBRow<SP::GetChampions>>& cRows, uint64 i64SessionID)
{
    Protocol::SCLoginAck cPkt;
    cPkt.set_issuccess(bIsSuccess);
    auto pcAccountInfo = cPkt.mutable_accountinfo();
    if (bIsSuccess)
    {
        for (DBRow<SP::GetChampions>& cRow : cRows)
        {
            if (pcAccountInfo->accountseq() <= 0)
                pcAccountInfo->set_accountseq(cRow.m_iAccountSeq);

            Protocol::ChampionInfo* pChamp = cPkt.add_champlist();
            pChamp->set_champseq(cRow.m_iChampionSeq);
            pChamp->set_champname(StringUtils::ToUtf8(std::wstring_view(cRow.GetChampionName())));
            
            Protocol::ChampionStat* pStat = pChamp->mutable_champstat();
            pStat->set_strength(cRow.m_iStrength);
            pStat->set_dexterity(cRow.m_iDexterity);
            pStat->set_intelligence(cRow.m_iIntelligence);
            pStat->set_vitality(cRow.m_iVitality);

        }
    }

    if (bIsSuccess == false)
        RemoveSession(i64SessionID);


    cPkt.set_issuccess(bIsSuccess);
    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cPkt);
    g_pSessionManager->Send(i64SessionID, pSendBuffer);
}
