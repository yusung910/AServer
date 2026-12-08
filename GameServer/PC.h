#pragma once
class PC
{
public:
    uint64 m_iSessionID = 0;
    uint64  m_iAccountId = 0;
    std::string m_strCharacterName;
    Protocol::PlayerType m_ePlayerType;
    PlayerSessionRef m_pSession;
};