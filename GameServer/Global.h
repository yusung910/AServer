#pragma once
#include "CorePCH.h"

enum class ESessionState :uint8
{
    Connected,
    LoggingIn,
    Authenticated,
    EnteringGame,
    InGame
};