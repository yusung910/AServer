#pragma once
class PC
{
public:
    uint64 m_iSessionID = 0;
    uint64 m_iAccountSeq = 0;
    std::string m_strAccountStr;
    Protocol::AccountType m_eAccountType = Protocol::AccountType::NONE;

    PlayerSessionRef m_pSession;
    Common::ChampionData m_cChampData;
};