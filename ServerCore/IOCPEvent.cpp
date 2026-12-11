#include "pch.h"
#include "IOCPEvent.h"

IOCPEvent::IOCPEvent(EventType eType) : m_eEventType(eType)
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
    m_iErrorCode = 0;
}
