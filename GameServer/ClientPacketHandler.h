#pragma once
#include "Protocol.pb.h"

using PacketHandlerFunc = std::function<bool(PacketSessionRef&, BYTE*, int32)>;
extern PacketHandlerFunc g_arrPacketHandler[UINT16_MAX + 1];

enum MessageID : uint16
{
    CSPingReq = 1000,
    SCPingAck = 1001,
    CSHostHelloReq = 1002,
    SCHostHelloAck = 1003,
    CSLoginReq = 1004,
    SCLoginAck = 1005,
    CSCreateChampionReq = 1006,
    SCCreateChampionAck = 1007,
    CSEnterGameReq = 1008,
    SCEnterGameAck = 1009,
    CSMoveReq = 1010,
    SCMoveNtf = 1011,
    SCSpawnNtf = 1012,
    SCDespawnNtf = 1013,
    CSChatReq = 1014,
    SCChatAck = 1015,
};

bool INVALID(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen);
bool Handle_CSPingReq(PacketSessionRef& pSession, Protocol::CSPingReq& cPkt);
bool Handle_CSHostHelloReq(PacketSessionRef& pSession, Protocol::CSHostHelloReq& cPkt);
bool Handle_CSLoginReq(PacketSessionRef& pSession, Protocol::CSLoginReq& cPkt);
bool Handle_CSCreateChampionReq(PacketSessionRef& pSession, Protocol::CSCreateChampionReq& cPkt);
bool Handle_CSEnterGameReq(PacketSessionRef& pSession, Protocol::CSEnterGameReq& cPkt);
bool Handle_CSMoveReq(PacketSessionRef& pSession, Protocol::CSMoveReq& cPkt);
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
        g_arrPacketHandler[MessageID::CSPingReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSPingReq>(Handle_CSPingReq, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::CSHostHelloReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSHostHelloReq>(Handle_CSHostHelloReq, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::CSLoginReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSLoginReq>(Handle_CSLoginReq, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::CSCreateChampionReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSCreateChampionReq>(Handle_CSCreateChampionReq, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::CSEnterGameReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSEnterGameReq>(Handle_CSEnterGameReq, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::CSMoveReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSMoveReq>(Handle_CSMoveReq, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::CSChatReq] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::CSChatReq>(Handle_CSChatReq, pSession, pBuffer, iLen);};
    }
    static bool HandlePacket(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
    {
        PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
        return g_arrPacketHandler[pcHeader->m_iId](pSession, pBuffer, iLen);
    }
    static SendBufferRef MakeSendBuffer(Protocol::SCPingAck& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCPingAck); }
    static SendBufferRef MakeSendBuffer(Protocol::SCHostHelloAck& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCHostHelloAck); }
    static SendBufferRef MakeSendBuffer(Protocol::SCLoginAck& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCLoginAck); }
    static SendBufferRef MakeSendBuffer(Protocol::SCCreateChampionAck& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCCreateChampionAck); }
    static SendBufferRef MakeSendBuffer(Protocol::SCEnterGameAck& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCEnterGameAck); }
    static SendBufferRef MakeSendBuffer(Protocol::SCMoveNtf& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCMoveNtf); }
    static SendBufferRef MakeSendBuffer(Protocol::SCSpawnNtf& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCSpawnNtf); }
    static SendBufferRef MakeSendBuffer(Protocol::SCDespawnNtf& cPkt) { return MakeSendBuffer(cPkt, MessageID::SCDespawnNtf); }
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
