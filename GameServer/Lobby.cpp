#include "pch.h"
#include "PC.h"
#include "Lobby.h"
#include "Zone.h"
#include "TaskQueue.h"
#include "PlayerSession.h"
#include "ClientPacketHandler.h"
#include "ThreadManager.h"
#include "PlayerSessionManager.h"
#include "StringUtils.h"

LobbyRef g_pLobby = nullptr;

Lobby::Lobby()
{
}

void Lobby::RequestChampionList(uint64 i64SessionID)
{
    auto pcSession = g_pSessionManager->Find(i64SessionID);
    if (pcSession == nullptr)
        return;

    const int64 i64AccountSeq = pcSession->GetAccountSeq();
    DBRow<SP::GetChampions> cRow;
    cRow.m_i64AccountSeq = i64AccountSeq;
    if (RequestDB<SP::GetChampions>(DBType::Game, pcSession, std::move(cRow), &Lobby::SendChampionList, i64SessionID, i64AccountSeq))
        return;

    Vector<DBRow<SP::GetChampions>> cEmpty;
    SendChampionList(false, cEmpty, i64SessionID, i64AccountSeq);
}

void Lobby::RequestChampionCreate(uint64 i64SessionID, Protocol::CSCreateChampionReq cPkt)
{
    auto pcSession = g_pSessionManager->Find(i64SessionID);
    if (pcSession == nullptr)
        return;

    const int64 i64AccountSeq = pcSession->GetAccountSeq();
    const auto& cChampInfo = cPkt.champinfo();
    DBRow<SP::InsertChampion> cRow;
    cRow.m_i64AccountSeq = i64AccountSeq;
    cRow.m_iChampionType = cChampInfo.champtype();
    cRow.SetChampionName(StringUtils::ToUtf8(cChampInfo.champname()));

    const bool bIsValid = cChampInfo.champname().empty() == false
        && cRow.m_iChampionType != Protocol::ChampionType::None
        && Protocol::ChampionType_IsValid(cRow.m_iChampionType);


    if (bIsValid && RequestDB<SP::InsertChampion>(DBType::Game, pcSession, std::move(cRow), &Lobby::SendCreatedChampionInfo, i64SessionID))
        return;

    SendCreatedChampionInfo(false, cRow, i64SessionID);
}

void Lobby::SendChampionList(bool bIsSuccess, Vector<DBRow<SP::GetChampions>>& cRows, uint64 i64SessionID, uint64 i64AccountSeq)
{
    auto pcSession = g_pSessionManager->Find(i64SessionID);
    if (pcSession == nullptr)
        return;

    Protocol::SCLoginAck cPkt;
    cPkt.set_issuccess(true);
    auto pcAccountInfo = cPkt.mutable_accountinfo();
    pcAccountInfo->set_accountseq(i64AccountSeq);
    if (bIsSuccess)
    {
        for (DBRow<SP::GetChampions>& cRow : cRows)
        {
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

    

    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cPkt);
    g_pSessionManager->Send(i64SessionID, pSendBuffer);
}

void Lobby::SendCreatedChampionInfo(bool bIsSuccess, DBRow<SP::InsertChampion>& cRows, uint64 i64SessionID)
{
    Protocol::SCCreateChampionAck cAck;
    cAck.set_issuccess(bIsSuccess);

    if (bIsSuccess)
    {
        auto champInfo = cAck.mutable_champinfo();
        champInfo->set_champname(StringUtils::ToUtf8(std::wstring_view(cRows.GetChampionName())));
        champInfo->set_champtype(cRows.m_iChampionType);
        champInfo->set_champseq(cRows.m_iChampionSeq);
        
        auto chamStat = champInfo->mutable_champstat();
        chamStat->set_dexterity(cRows.m_iDexterity);
        chamStat->set_intelligence(cRows.m_iIntelligence);
        chamStat->set_strength(cRows.m_iStrength);
        chamStat->set_vitality(cRows.m_iVitality);

    }
    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cAck);
    g_pSessionManager->Send(i64SessionID, pSendBuffer);
}