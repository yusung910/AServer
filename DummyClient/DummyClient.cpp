#include "pch.h"
#include <iostream>
#include "Service.h"
#include "Session.h"
#include "ThreadManager.h"
#include "BufferReader.h"
#include "ServerPacketHandler.h"
#include "ClientSession.h"


int main()
{
    ::SetConsoleOutputCP(CP_UTF8);     // 콘솔이 출력 바이트를 UTF-8로 해석
    ::SetConsoleCP(CP_UTF8);           // 입력(exit 명령 등)도 UTF-8
    std::setlocale(LC_ALL, ".UTF8");   // wprintf 계열이 와이드 → UTF-8로 변환하도록

    ServerPacketHandler::Init();

    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    ClientServiceRef pService = MakeShared<ClientService>(
        NetworkAddress(L"192.168.45.70", 7878),
        MakeShared<IOCPCore>(),
        MakeShared<ClientSession>,
        5
    );

    ASSERT_CRASH(pService->Start());

    for (int32 i = 0; i < 2; i++)
    {
        g_pThreadManager->Launch([=]() {
            while (true)
            {
                pService->GetIOCPCore()->Dispatch();
            }
            });
    }

    while (true)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        for (auto& [i64SessionID, pSession] : pService->GetSessions())
        {
            auto pClientSession = std::static_pointer_cast<ClientSession>(pSession);
            if (pClientSession->m_bEntered.load())
                pClientSession->SendRandomChat();
        }
    }

    g_pThreadManager->Join();
    return 0;
}