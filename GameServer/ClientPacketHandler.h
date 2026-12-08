#pragma once
#include "Protocol.pb.h"

using PacketHandlerFunc = std::function<bool(PacketSessionRef&, BYTE*, int32)>;
extern PacketHandlerFunc g_arrPacketHandler[UINT16_MAX + 1];

enum MessageID : uint16
{
    CSHostHelloReq = 1000,
    SCHostHelloAck = 1001,
    CSLoginReq = 1002,
    SCLoginAck = 1003,
    CSEnterGameReq = 1004,
    SCEnterGameAck = 1005,
    CSChatReq = 1006,
    SCChatAck = 1007,
};

bool INVALID(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen);
bool Handle_CSHostHelloReq(PacketSessionRef& pSession, Protocol::CSHostHelloReq& cPkt);
bool Handle_CSLoginReq(PacketSessionRef& pSession, Protocol::CSLoginReq& cPkt);
bool Handle_CSEnterGameReq(PacketSessionRef& pSession, Protocol::CSEnterGameReq& cPkt);
bool Handle_CSChatReq(PacketSessionRef& pSession, Protocol::CSChatReq& cPkt);

class ClientPacketHandler
{
public:
    static void Init()
    {
        for (int32 i = 0; i < UINT16_MAX + 1; i++)
        {
            g_arrPacketHandler[i] = INVALID;
        }
        g_arrPacketHandler[MessageID::CSHostHelloReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSHostHelloReq>(Handle_CSHostHelloReq, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::CSLoginReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSLoginReq>(Handle_CSLoginReq, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::CSEnterGameReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSEnterGameReq>(Handle_CSEnterGameReq, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::CSChatReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSChatReq>(Handle_CSChatReq, pSession, pBuffer, iLen);};
    }
    static bool HandlePacket(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
    {
        PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
        return g_arrPacketHandler[pcHeader->m_iId](pSession, pBuffer, iLen);
    }
    static SendBufferRef MakeSendBuffer(Protocol::SCHostHelloAck& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCHostHelloAck); }
    static SendBufferRef MakeSendBuffer(Protocol::SCLoginAck& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCLoginAck); }
    static SendBufferRef MakeSendBuffer(Protocol::SCEnterGameAck& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCEnterGameAck); }
    static SendBufferRef MakeSendBuffer(Protocol::SCChatAck& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCChatAck); }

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
