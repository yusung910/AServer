#include "pch.h"
#include "Zone.h"
#include "Login.h"
#include "ClientPacketHandler.h"

ZoneRef g_pZone = nullptr;

void Zone::OnEnterGame(PCRef pcChampion)
{
    if (pcChampion == nullptr)
        return;

    if (pcChampion->m_pSession == nullptr)
        return;

    PlayerSessionRef pPlayerSession = pcChampion->m_pSession;
    if (pPlayerSession->IsConnected() == false)
        return;

    m_mapPlayers.emplace(pPlayerSession->GetSessionID(), pcChampion);
    Protocol::SCEnterGameAck cAck;
    Common::ChampionData cChampData = pcChampion->m_cChampData;

    cAck.set_issuccess(true);

    auto champInfo = cAck.mutable_champinfo();
    champInfo->set_champseq(cChampData.i64ChampSeq);
    champInfo->set_champname(cChampData.strChampName);
    champInfo->set_champtype(static_cast<int32>(pcChampion->m_cChampData.eChampType));

    auto champStat = champInfo->mutable_champstat();
    champStat->set_strength(cChampData.cChampStat.iStrength);
    champStat->set_dexterity(cChampData.cChampStat.iDexterity);
    champStat->set_intelligence(cChampData.cChampStat.iIntelligence);
    champStat->set_vitality(cChampData.cChampStat.iVitality);

    auto champPos = champInfo->mutable_champposinfo();
    champPos->set_x(cChampData.cPos.x);
    champPos->set_y(cChampData.cPos.y);
    champPos->set_z(cChampData.cPos.z);
    champPos->set_yaw(cChampData.cPos.yaw);

    pPlayerSession->Send(ClientPacketHandler::MakeSendBuffer(cAck));

    pPlayerSession->CompleteEnterGame(cChampData.i64ChampSeq);
}

void Zone::Leave(PCRef pcChampion)
{
}

void Zone::Move(PCRef pcChampion)
{
}

void Zone::Broadcast(SendBufferRef pcSendBuffer)
{

}


