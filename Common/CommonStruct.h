#pragma once
#include <cstdint>
#include <string>
#include "Position.h"

namespace Common
{
    enum class ChampionType : std::uint8_t
    {
        None = 0,
        Warrior,
        Archer,
        Mage,
        Max
    };

    struct ChampionStat
    {
        std::int32_t iStrength = 0;
        std::int32_t iDexterity = 0;
        std::int32_t iIntelligence = 0;
        std::int32_t iVitality = 0;
    };

    struct ChampionData
    {
        std::uint64_t i64ChampSeq = 0;
        std::string strChampName; //utf-8
        ChampionType eChampType = ChampionType::None;
        ChampionStat cChampStat;
        Position cPos;
    };

    constexpr bool IsValid(ChampionType type)
    {
        return type > ChampionType::None && type < ChampionType::Max;
    }
}