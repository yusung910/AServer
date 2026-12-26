#include "pch.h"
#include "Zone.h"
#include "Login.h"

ZoneRef g_pZone = nullptr;

void Zone::OnEnterGame(uint64 i64SessionID, Protocol::CSEnterGameReq cPkt)
{
    //to do : 캐릭터 정보 조회
    
    //접속 완료
    
}

void Zone::Leave(PCRef pcChampion)
{
}

void Zone::Move(PCRef pcChampion)
{
}

void Zone::Broadcast(SendBufferRef pcSendBuffer)
{

}


