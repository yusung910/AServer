#include "pch.h"
#include "ClientSession.h"
#include "ServerPacketHandler.h"

void ClientSession::SendRandomChat()
{
    Protocol::CSChatReq cReq;

    cReq.set_message("테스트 메세지");
    auto pSendBuffer = ServerPacketHandler::MakeSendBuffer(cReq);

    Send(pSendBuffer);
}
