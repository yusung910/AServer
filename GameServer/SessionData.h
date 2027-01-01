#pragma once
#include "pch.h"
#include "LockQueue.h"

enum class ESessionData : uint8
{
    Accept,
    Packet,
    Close
};

struct SessionData
{
    ESessionData eType = ESessionData::Accept;
    PlayerSessionRef pSession;
    Vector<BYTE> vecPacket;
};

using SessionDataRef = std::shared_ptr<SessionData>;
using SessionDataQueue = LockQueue<SessionDataRef>;

extern std::shared_ptr<SessionDataQueue> g_pSessionDataQueue;
