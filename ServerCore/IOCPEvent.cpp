#include "pch.h"
#include "IOCPEvent.h"

IOCPEvent::IOCPEvent(EventType t) : eventType(t)
{
    Init();
}

void IOCPEvent::Init()
{
    OVERLAPPED::hEvent = 0;
    OVERLAPPED::Internal = 0;
    OVERLAPPED::InternalHigh = 0;
    OVERLAPPED::Offset = 0;
    OVERLAPPED::OffsetHigh = 0;
}
