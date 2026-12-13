#include "pch.h"
#include <iostream>
#include "Service.h"
#include "Session.h"
#include "ThreadManager.h"
#include "BufferReader.h"
#include "ServerPacketHandler.h"
#include "ClientSession.h"
#include "DummyStats.h"
#include "DummyConfig.h"

Atomic<bool> g_bRunning = true;

int main()
{
    ::SetConsoleOutputCP(CP_UTF8);     // 콘솔이 출력 바이트를 UTF-8로 해석
    ::SetConsoleCP(CP_UTF8);           // 입력(exit 명령 등)도 UTF-8
    std::setlocale(LC_ALL, ".UTF8");   // wprintf 계열이 와이드 → UTF-8로 변환하도록

    const DummyConfig cCfg = LoadDummyConfig();

    g_cStats.OpenCsv(cCfg.iClientCount, cCfg.iIntervalMs,
        cCfg.eMode == TestMode::Chat ? "Chat" : "Ping");

    ServerPacketHandler::Init();

    ClientServiceRef pService = MakeShared<ClientService>(
        NetworkAddress(cCfg.strIP, cCfg.iPort),
        MakeShared<IOCPCore>(),
        MakeShared<ClientSession>,
        cCfg.iClientCount
    );

    // pService->Start() 는 호출하지 않음 : 전원 동시 접속이 되므로 아래에서 직접 ramp
    //ASSERT_CRASH(pService->Start());

    // ---------------- IOCP 워커 ----------------
    for (int32 i = 0; i < cCfg.iThreadCount; i++)
    {
        g_pThreadManager->Launch([=]() {
            while (g_bRunning.load())
                pService->GetIOCPCore()->Dispatch(10);
        });
    }

    // ---------------- 메인 틱 루프 ----------------
    constexpr uint64 TICK_US = 10'000;  //10ms
    constexpr uint64 TICKS_PER_SEC = 1'000'000 / TICK_US;
    const uint64 iSlotCount = std::max<uint64>(1, cCfg.iIntervalMs * 1000ull / TICK_US);

    //클라이언트 갯수만큼 할당
    Vector<ClientSessionRef> vecSessions;
    vecSessions.reserve(cCfg.iClientCount);
    
    const uint64 i64StartUs = NowUs();
    for (uint64 iTick = 1; ; iTick++)
    {
        std::this_thread::sleep_until(std::chrono::steady_clock::time_point(
            std::chrono::microseconds(i64StartUs + iTick * TICK_US)));

        // Ramp : 경과 시간 기준으로 "지금까지 접속시켰어야 할 수"까지 채움
        const uint64 iTarget = std::min<uint64>(cCfg.iClientCount,
            cCfg.iRampPerSec * iTick / TICKS_PER_SEC);

        while (vecSessions.size() < iTarget)
        {
            auto pSession = std::static_pointer_cast<ClientSession>(pService->CreateSession());
            if (pSession == nullptr || pSession->Connect() == false)
                g_cStats.m_iConnectFailed.fetch_add(1, std::memory_order_relaxed);
            vecSessions.push_back(pSession);         // 실패해도 칸은 채움 (재시도 무한루프 방지)
        }

        // Send : 이번 틱 슬롯에 속한 세션만 (i % iSlotCount == iTick % iSlotCount)
        for (size_t i = iTick % iSlotCount; i < vecSessions.size(); i += iSlotCount)
        {
            const ClientSessionRef& pSession = vecSessions[i];
            if (pSession == nullptr || pSession->m_bEntered.load() == false)
                continue;

            if (cCfg.eMode == TestMode::Chat)
                pSession->SendChat();
            else
                pSession->SendPing();
        }

        // Report : 1초마다
        if (iTick % TICKS_PER_SEC == 0)
        {
            const uint64 iSec = iTick / TICKS_PER_SEC;
            g_cStats.Report(iSec);
            if (cCfg.iDurationSec != 0 && iSec >= static_cast<uint64>(cCfg.iDurationSec))
                break;
        }
    }
    g_cStats.PrintSummary();

    // ---------------- 종료 ----------------
    for (auto& pSession : vecSessions)
        if (pSession != nullptr)
            pSession->Disconnect(L"Test End");

    std::this_thread::sleep_for(std::chrono::seconds(1));   // DisconnectEx 완료를 워커가 처리할 시간
    g_bRunning.store(false);
    g_pThreadManager->Join();

    vecSessions.clear();
    pService->ReleaseService();
    return 0;
}