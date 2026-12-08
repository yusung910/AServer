#pragma once
#include "Protocol.pb.h"

using PacketHandlerFunc = std::function<bool(PacketSessionRef&, BYTE*, int32)>;
extern PacketHandlerFunc g_arrPacketHandler[UINT16_MAX + 1];

enum MessageID : uint16
{
{%- for pkt in parser.total_pkt %}
    {{pkt.name}} = {{pkt.id}},
{%- endfor %}
};

bool INVALID(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen);
{%- for pkt in parser.recv_pkt%}
bool Handle_{{pkt.name}}(PacketSessionRef& pSession, Protocol::{{pkt.name}}& cPkt);
{%- endfor %}

class {{output}}
{
public:
    static void Init()
    {
        for (int32 i = 0; i < UINT16_MAX + 1; i++)
        {
            g_arrPacketHandler[i] = INVALID;
        }

{%- for pkt in parser.recv_pkt %}
        g_arrPacketHandler[MessageID::{{pkt.name}}] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::{{pkt.name}}>(Handle_{{pkt.name}}, pSession, pBuffer, iLen);};
{%- endfor %}
    }
    static bool HandlePacket(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
    {
        PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
        return g_arrPacketHandler[pcHeader->m_iId](pSession, pBuffer, iLen);
    }

{%- for pkt in parser.send_pkt%}
    static SendBufferRef MakeSendBuffer(Protocol::{{pkt.name}}& cPkt) { return MakeSendBuffer(cPkt, MessageID::{{pkt.name}}); }
{%- endfor%}

private:

    template<typename PacketType, typename ProcessFunc>
    static bool HandlePacket(ProcessFunc fnFunc, PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
    {
        PacketType cPkt;
        if (cPkt.ParseFromArray(&pBuffer[sizeof(PacketHeader)], iLen - sizeof(PacketHeader)) == false)
            return false;
        return fnFunc(pSession, cPkt);
    }

    template<typename T>
    static SendBufferRef MakeSendBuffer(T& cPkt, uint16 iPktID)
    {
        const uint16 iDataSize = static_cast<uint16>(cPkt.ByteSizeLong());
        const uint16 iPacketSize = iDataSize + sizeof(PacketHeader);

        SendBufferRef pSendBuffer = g_pSendBufferManager->Open(iPacketSize);
        PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pSendBuffer->Buffer());
        pcHeader->m_iSize = iPacketSize;
        pcHeader->m_iId = iPktID;

        ASSERT_CRASH(cPkt.SerializeToArray(&pcHeader[1], iDataSize));

        pSendBuffer->Close(iPacketSize);
        return pSendBuffer;
    }
};
