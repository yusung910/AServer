#include "pch.h"
#include "ClientPacketHandler.h"
#include "PlayerSession.h"
#include "PC.h"
#include "DBManager.h"

PacketHandlerFunc g_arrPacketHandler[UINT16_MAX];

bool INVALID(PacketSessionRef& pSession, BYTE* pBuffer, int32 iLen)
{
    PacketHeader* pcHeader = reinterpret_cast<PacketHeader*>(pBuffer);
    // TODO : Log
    return false;
}

bool Handle_CSHostHelloReq(PacketSessionRef& pSession, Protocol::CSHostHelloReq& cPkt)
{
    // TODO
    return true;
}

bool Handle_CSLoginReq(PacketSessionRef& pSession, Protocol::CSLoginReq& cPkt)
{
    if (pSession == nullptr)
        return false;

    // TODO
    PlayerSessionRef pPlayerSession = std::static_pointer_cast<PlayerSession>(pSession);
    if (nullptr == pPlayerSession)
        return false;
    Protocol::SCLoginAck cLoginAck;
    cLoginAck.set_issuccess(true);

    static Atomic<uint64> i64PCId = 1;
    {
        auto pPC = cLoginAck.add_playerinfo();
        pPC->set_name("Hezek");
        
        PCRef pPlayerRef = MakeShared<PC>();
        pPlayerRef->m_iPCId = i64PCId++;
        pPlayerRef->m_strCharacterName = pPC->name();
        pPlayerRef->m_pSession = pPlayerSession;

        pPlayerSession->AddPC(pPlayerRef);
    }
    // ── 1. 패킷 값은 복사 (핸들러가 끝나면 cPkt는 사라짐) ──
    String strAccountID = FileUtils::Convert(cPkt.account());       // UTF-8 → WCHAR
    const uint64 i64Key = std::hash<String>{}(strAccountID);         // 같은 계정 → 같은 DB 스레드

    // ── 2. DB 결과를 담을 그릇 (DB 스레드가 쓰고, 콜백이 읽음) ──
    struct LoginResult
    {
        int32 iAccountSeq = 0;
        WCHAR szAccountID[256] = {};
        int32 iAccountStatus = 0;
        int32 iAccountType = 0;
        int32 iLoginPlatformType = 0;
        int32 iClientType = 0;
        int32 iAppVersion = 0;
        int32 iBuildType = 0;
        int32 iConnectServerID = 0;
        int32 iIPAddress32 = 0;
        TIMESTAMP_STRUCT cCreateDate = {};
        TIMESTAMP_STRUCT cUpdateDate = {};
    };
    auto pParam = MakeShared<LoginResult>();
    pParam->szAccountID = strAccountID;

    DBTaskRef pcDBTask = MakeShared<DBTask>(g_pGlobalTaskQueue
        // ① DB 스레드에서 실행: 세션/패킷/게임 객체 사용 금지
        , [strAccountID, pParam](DBConnection* pConn) -> bool
        {
        

        }
        , [&](){
            
    });

    g_pDBManager->Push(0, pcDBTask);

    auto pSendBuffer = ClientPacketHandler::MakeSendBuffer(cLoginAck);
    pPlayerSession->Send(pSendBuffer);

    return true;
}

bool Handle_CSEnterGameReq(PacketSessionRef& pSession, Protocol::CSEnterGameReq& cPkt)
{
    // TODO
    return true;
}

bool Handle_CSChatReq(PacketSessionRef& pSession, Protocol::CSChatReq& cPkt)
{
    return true;
}
