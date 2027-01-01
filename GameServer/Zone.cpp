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

    pPlayerSession->CompleteEnterGame(pcChampion->m_cChampData.i64ChampSeq);

    SendEnterGameAck(pcChampion);
}

void Zone::Leave(uint64 i64SessionID)
{
    auto pcPC = FindPCBySessionID(i64SessionID);
    if (pcPC == nullptr)
        return;

    Protocol::SCDespawnNtf cNtf;
    cNtf.set_champseq(pcPC->m_cChampData.i64ChampSeq);

    m_mapPlayers.erase(i64SessionID);
    Broadcast(ClientPacketHandler::MakeSendBuffer(cNtf));
}

void Zone::Move(PCRef pcChampion)
{
}

void Zone::Broadcast(SendBufferRef pcSendBuffer)
{

}

void Zone::FillChampionInfo(const Common::ChampionData& cData, Protocol::ChampionInfo* pcInfo)
{
    pcInfo->set_champseq(cData.i64ChampSeq);
    pcInfo->set_champname(cData.strChampName);
    pcInfo->set_champtype(static_cast<int32>(cData.eChampType));

    auto champStat = pcInfo->mutable_champstat();
    champStat->set_strength(cData.cChampStat.iStrength);
    champStat->set_dexterity(cData.cChampStat.iDexterity);
    champStat->set_intelligence(cData.cChampStat.iIntelligence);
    champStat->set_vitality(cData.cChampStat.iVitality);

    auto champPos = pcInfo->mutable_champposinfo();
    champPos->set_x(cData.cPos.x);
    champPos->set_y(cData.cPos.y);
    champPos->set_z(cData.cPos.z);
    champPos->set_yaw(cData.cPos.yaw);
}

void Zone::SendEnterGameAck(const PCRef & pcChamp)
{
    Protocol::SCEnterGameAck cAck;
    cAck.set_issuccess(true);
    FillChampionInfo(pcChamp->m_cChampData, cAck.mutable_champinfo());

    pcChamp->m_pSession->Send(ClientPacketHandler::MakeSendBuffer(cAck));

}

PCRef Zone::FindPCBySessionID(uint64 i64SessionID)
{
    auto pcIter = m_mapPlayers.find(i64SessionID);
    if (pcIter == m_mapPlayers.end())
        return nullptr;
    return pcIter->second;
}


