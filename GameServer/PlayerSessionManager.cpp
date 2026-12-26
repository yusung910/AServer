#include "pch.h"
#include "PlayerSessionManager.h"
#include "PlayerSession.h"

PlayerSessionManagerRef g_pSessionManager = nullptr;
void PlayerSessionManager::Add(PlayerSessionRef pSession)
{
    WRITE_LOCK;
    m_mapAccount.emplace(pSession->GetSessionID(), pSession);
}

void PlayerSessionManager::Remove(PlayerSessionRef pSession)
{
    WRITE_LOCK;
    m_mapAccount.erase(pSession->GetSessionID());
}

void PlayerSessionManager::Remove(uint64 i64SessionID)
{
    WRITE_LOCK;
    auto pcSession = Find(i64SessionID);
    if (pcSession != nullptr)
        Remove(pcSession);
}

PlayerSessionRef PlayerSessionManager::Find(uint64 i64SessionID)
{
    READ_LOCK;
    auto it = m_mapAccount.find(i64SessionID);
    if (it == m_mapAccount.end())
        return nullptr;
    return it->second;
}

void PlayerSessionManager::Broadcast(SendBufferRef pSendBuffer)
{
    WRITE_LOCK;
    //아래의 반복문을 실행 하는 도중
    //클라이언트가 강제로 종료하게 될 경우
    //session->Send()함수를 통해
    //Session::RegisterSend() 함수가 실행 될 때
    //IOCP 에러가 발생하게 되면서
    //Session::HandleError(int32 errorCode) 함수 내부에 있는
    //Disconnect() 함수가 실행 되게 된다
    //Disconnect() 함수가 실행 되면서 _sessions 포인터 변수를 접근해서
    //강제로 erase하게 됨
    //때문에 포인터 주소 오염이 발생하게 되면서 에러 발생

    // 해결 하기 위해서는
    // RegisterDisconnect() 함수에서
    // _sessions 변수를 접근해서 제거하는것이 아니라
    // ProcessDisconnect()함수에서 진행, 이유는 
    // ProcessDisconnect()함수가 실행될 때는
    // iocp 통신을 통해서 실행되게 되므로 별도의 쓰레드에서 실행하기 때문

    //결국 포인터의 생명주기 때문
    for (auto& [i64SessionID, pSession] : m_mapAccount)
    {
        pSession->Send(pSendBuffer);
    }
}

void PlayerSessionManager::Send(uint64 i64SessionID, SendBufferRef pSendBuffer)
{
    PlayerSessionRef pSession = Find(i64SessionID);
    if (pSession)
    {
        pSession->Send(pSendBuffer);
    }
    else
    {
        std::cout << "SessionID : " << i64SessionID << " Is null";
    }
}
