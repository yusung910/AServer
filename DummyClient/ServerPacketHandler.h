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
bool Handle_SCPingAck(PacketSessionRef& pSession, Protocol::SCPingAck& cPkt);
bool Handle_SCHostHelloAck(PacketSessionRef& pSession, Protocol::SCHostHelloAck& cPkt);
bool Handle_SCLoginAck(PacketSessionRef& pSession, Protocol::SCLoginAck& cPkt);
bool Handle_SCCreateChampionAck(PacketSessionRef& pSession, Protocol::SCCreateChampionAck& cPkt);
bool Handle_SCEnterGameAck(PacketSessionRef& pSession, Protocol::SCEnterGameAck& cPkt);
bool Handle_SCMoveNtf(PacketSessionRef& pSession, Protocol::SCMoveNtf& cPkt);
bool Handle_SCSpawnNtf(PacketSessionRef& pSession, Protocol::SCSpawnNtf& cPkt);
bool Handle_SCDespawnNtf(PacketSessionRef& pSession, Protocol::SCDespawnNtf& cPkt);
bool Handle_SCChatAck(PacketSessionRef& pSession, Protocol::SCChatAck& cPkt);

class ServerPacketHandler
{
public:
    static void Init()
    {
        for (int32 i = 0; i < UINT16_MAX + 1; i++)
        {
            g_arrPacketHandler[i] = INVALID;
        }
        g_arrPacketHandler[MessageID::SCPingAck] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::SCPingAck>(Handle_SCPingAck, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::SCHostHelloAck] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::SCHostHelloAck>(Handle_SCHostHelloAck, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::SCLoginAck] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::SCLoginAck>(Handle_SCLoginAck, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::SCCreateChampionAck] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::SCCreateChampionAck>(Handle_SCCreateChampionAck, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::SCEnterGameAck] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::SCEnterGameAck>(Handle_SCEnterGameAck, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::SCMoveNtf] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::SCMoveNtf>(Handle_SCMoveNtf, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::SCSpawnNtf] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::SCSpawnNtf>(Handle_SCSpawnNtf, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::SCDespawnNtf] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::SCDespawnNtf>(Handle_SCDespawnNtf, pSession, pBuffer, iLen);};
        g_arrPacketHandler[MessageID::SCChatAck] = [](PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen){return HandlePacket<Protocol::SCChatAck>(Handle_SCChatAck, pSession, pBuffer, iLen);};
    }
    static bool HandlePacket(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
    {
        PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
        return g_arrPacketHandler[pcHeader->m_iId](pSession, pBuffer, iLen);
    }
    static SendBufferRef MakeSendBuffer(Protocol::CSPingReq& cPkt) { return MakeSendBuffer(cPkt, MessageID::CSPingReq); }
    static SendBufferRef MakeSendBuffer(Protocol::CSHostHelloReq& cPkt) { return MakeSendBuffer(cPkt, MessageID::CSHostHelloReq); }
    static SendBufferRef MakeSendBuffer(Protocol::CSLoginReq& cPkt) { return MakeSendBuffer(cPkt, MessageID::CSLoginReq); }
    static SendBufferRef MakeSendBuffer(Protocol::CSCreateChampionReq& cPkt) { return MakeSendBuffer(cPkt, MessageID::CSCreateChampionReq); }
    static SendBufferRef MakeSendBuffer(Protocol::CSEnterGameReq& cPkt) { return MakeSendBuffer(cPkt, MessageID::CSEnterGameReq); }
    static SendBufferRef MakeSendBuffer(Protocol::CSMoveReq& cPkt) { return MakeSendBuffer(cPkt, MessageID::CSMoveReq); }
    static SendBufferRef MakeSendBuffer(Protocol::CSChatReq& cPkt) { return MakeSendBuffer(cPkt, MessageID::CSChatReq); }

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
