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

void Lobby::RequestChampionList(const PlayerSessionRef& pSession)
{
    if (pSession == nullptr)
        return;

    const int64 i64AccountSeq = pSession->GetAccountSeq();
    FGetChampionList cParam;
    cParam.m_i64AccountSeq = i64AccountSeq;

    if (RequestDB<FGetChampionList>(DBType::Game, pSession, cParam, &Lobby::SendChampionList))
        return;

    Vector<FGetChampionList> cRows;
    SendChampionList(false, pSession, cParam, cRows);
}

void Lobby::RequestChampionCreate(uint64 i64SessionID, Protocol::CSCreateChampionReq cPkt)
{
    auto pcSession = g_pSessionManager->Find(i64SessionID);
    if (pcSession == nullptr)
        return;

    if (false == pcSession->IsLogin()) //추후 에러 코드 전송
        return;

    const int64 i64AccountSeq = pcSession->GetAccountSeq();
    const auto& cChampInfo = cPkt.champinfo();
    FInsertChampion cRow;
    cRow.m_i64AccountSeq = i64AccountSeq;
    cRow.m_iChampionType = cChampInfo.champtype();
    cRow.SetChampionName(StringUtils::ToUtf8(cChampInfo.champname()));

    const bool bIsValid = cChampInfo.champname().empty() == false
        && cRow.m_iChampionType != Protocol::ChampionType::None
        && Protocol::ChampionType_IsValid(cRow.m_iChampionType);


    if (bIsValid && RequestDB<FInsertChampion>(DBType::Game, pcSession, cRow, &Lobby::SendCreatedChampionInfo))
        return;

    Vector<FInsertChampion> cRows;
    SendCreatedChampionInfo(false, pcSession, cRow, nullptr);
}

void Lobby::RequestEnterGame(const PlayerSessionRef& pPlayerSession, Protocol::CSEnterGameReq cPkt)
{
    if (pPlayerSession == nullptr)
        return;
    if (pPlayerSession->TryBeginEnterGame() == false)
        return;

    FGetChampionInfo cParam;
    cParam.m_i64AccountSeq = pPlayerSession->GetAccountSeq();
    cParam.m_i64ChampionSeq = static_cast<uint64>(cPkt.champseq());

    if (RequestDB<FGetChampionInfo>(DBType::Game, pPlayerSession, cParam, &Lobby::OnGetChampInfo) == false)
        OnGetChampInfo(false, pPlayerSession, cParam, nullptr);

}


void Lobby::SendChampionList(bool bIsSuccess, const PlayerSessionRef& pSession, FGetChampionList& cParam, Vector<FGetChampionList>& cRows)
{
    Protocol::SCLoginAck cPkt;
    cPkt.set_issuccess(true);
    auto pcAccountInfo = cPkt.mutable_accountinfo();
    pcAccountInfo->set_accountseq(cParam.m_i64AccountSeq);
    if (bIsSuccess)
    {
        for (FGetChampionList& cRow : cRows)
        {
            Protocol::ChampionInfo* pChamp = cPkt.add_champlist();
            pChamp->set_champseq(cRow.m_i64ChampionSeq);
            pChamp->set_champname(StringUtils::ToUtf8(std::wstring_view(cRow.GetChampionName())));
            pChamp->set_champtype(cRow.m_iChampionType);

            Protocol::ChampionStat* pStat = pChamp->mutable_champstat();
            pStat->set_strength(cRow.m_iStrength);
            pStat->set_dexterity(cRow.m_iDexterity);
            pStat->set_intelligence(cRow.m_iIntelligence);
            pStat->set_vitality(cRow.m_iVitality);
            
        }
    }

    

    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cPkt);
    pSession->Send(pSendBuffer);
}

void Lobby::SendCreatedChampionInfo(bool bIsSuccess, const PlayerSessionRef& pSession, FInsertChampion& cParam, FInsertChampion* cRow)
{
    Protocol::SCCreateChampionAck cAck;
    cAck.set_issuccess(bIsSuccess && cRow != nullptr);

    if (bIsSuccess)
    {
        if (cRow != nullptr)
        {
            auto champInfo = cAck.mutable_champinfo();
            champInfo->set_champname(StringUtils::ToUtf8(std::wstring_view(cRow->GetChampionName())));
            champInfo->set_champtype(cRow->m_iChampionType);
            champInfo->set_champseq(cRow->m_i64ChampionSeq);
        
            auto chamStat = champInfo->mutable_champstat();
            chamStat->set_dexterity(cRow->m_iDexterity);
            chamStat->set_intelligence(cRow->m_iIntelligence);
            chamStat->set_strength(cRow->m_iStrength);
            chamStat->set_vitality(cRow->m_iVitality);
        }

    }
    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cAck);
    pSession->Send(pSendBuffer);
}

void Lobby::OnGetChampInfo(bool bIsSuccess, const PlayerSessionRef& pSession, FGetChampionInfo& cParam, FGetChampionInfo* cRow)
{
    if (bIsSuccess == false || cRow == nullptr)
    {
        pSession->FailEntergame();

        Protocol::SCEnterGameAck cAck;
        cAck.set_issuccess(false);
        pSession->Send(ClientPacketHandler::MakeSendBuffer(cAck));
        return;
    }

    PCRef pPC = MakeShared<PC>();
    pPC->m_iSessionID = pSession->GetSessionID();
    pPC->m_iAccountSeq = pSession->GetAccountSeq();
    pPC->m_pSession = pSession;

    auto& cData = pPC->m_cChampData;
    cData.i64ChampSeq = cRow->m_i64ChampionSeq;
    cData.strChampName = StringUtils::ToUtf8(std::wstring_view(cRow->GetChampionName()));
    cData.eChampType = static_cast<Common::ChampionType>(cRow->m_iChampionType);
    cData.cChampStat.iStrength = cRow->m_iStrength;
    cData.cChampStat.iDexterity = cRow->m_iDexterity;
    cData.cChampStat.iIntelligence = cRow->m_iIntelligence;
    cData.cChampStat.iVitality = cRow->m_iVitality;
    cData.cPos.x = cRow->m_fPosX;
    cData.cPos.y = cRow->m_fPosY;
    cData.cPos.z = cRow->m_fPosZ;
    cData.cPos.yaw = cRow->m_fPosYaw;

    g_pZone->DoAsync([pPC]() { g_pZone->OnEnterGame(pPC); });
}
