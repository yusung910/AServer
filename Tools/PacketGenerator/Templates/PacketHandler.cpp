#include "pch.h"
#include "{{output}}.h"

PacketHandlerFunc g_arrPacketHandler[UINT16_MAX];

bool INVALID(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
{
    PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
    // TODO : Log
    return false;
}
{{handlers}}