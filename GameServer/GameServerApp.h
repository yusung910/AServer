#pragma once
#include "CorePCH.h"
#include "SessionData.h"

class GameServerApp
{
public:
    void Init();      // 콘솔 설정, DB 설정, 콘텐츠 생성, 네트워크 시작, 워커/입력 스레드 실행
    void Run();       // 종료 요청이 올 때까지 모니터링 루프
    void Shutdown();  // ①~⑤ 종료 순서

    static void RequestShutdown() { s_bShutdownRequested.store(true); };
    static bool IsRequestShutdown() { return s_bShutdownRequested.load(); };

private:
    void InitConsole();      // SetConsoleOutputCP / SetConsoleCP / setlocale
    void InitDB();           // DBConfig.xml 읽기 → DBManager 생성 및 Start
    void InitContents();     // ClientPacketHandler::Init, g_pLogin / g_pLobby / g_pSessionManager 생성
    void StartNetwork();     // ServerService 생성 및 Start
    void LaunchWorkers();    // 코어 수만큼 WorkerLoop 실행
    void StartInputThread(); // exit / crash 명령 처리
    void WorkerLoop();       // 지금의 DoWorkerTask
    void LogicLoop();

    void Process();
    void ProcessSession();
    void ProcessAccept(const PlayerSessionRef& pSession);
    void ProcessPacket(const SessionDataRef& pData);
    void ProcessClose(const PlayerSessionRef& pSession);

    void MonitorLoop();      // ProcessMonitor + CSVWriter

    static BOOL WINAPI ConsoleCtrlHandler(DWORD dwType);
private:
    ServerServiceRef m_pGameService;
    static Atomic<bool> s_bServerRunning;
    static Atomic<bool> s_bShutdownRequested;
};

