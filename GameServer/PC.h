#pragma once
class PC
{
public:
    uint64 m_iSessionID = 0;
    uint64 m_iAccountId = 0;
    std::string m_strAccountStr;
    Protocol::AccountType m_eAccountType;

    PlayerSessionRef m_pSession;
};