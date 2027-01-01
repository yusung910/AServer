#include "pch.h" 
#include "GameServerApp.h"

#include "ThreadManager.h"
#include "Service.h"

#include "PlayerSession.h"
#include "PlayerSessionManager.h"
#include "ClientPacketHandler.h"
#include "TaskQueue.h"

#include "DBManager.h"
#include "XmlParser.h"
#include "Global.h"
#include "ProcessMonitor.h"
#include "CSVWriter.h"
#include "Login.h"
#include "Lobby.h"
#include "Zone.h"

std::shared_ptr<SessionDataQueue> g_pSessionDataQueue = nullptr;
enum
{
    WORKER_TICK = 64,
    LOGIC_TICK = 20
};


void GameServerApp::Init()
{
    InitConsole();
    InitDB();
    InitContents();
}
    
void GameServerApp::Run()
{
    StartNetwork();
    LaunchWorkers();
    StartInputThread();
    MonitorLoop();
}

void GameServerApp::Shutdown()
{
    //서비스 종료
    m_pGameService->CloseService();

    // 세션 정리를 기다림 (Disconnect는 비동기, 제한 시간 5초)
    const uint64 i64Deadline = ::GetTickCount64() + 5000;
    while (m_pGameService->GetCurrentSessionCount() > 0 && ::GetTickCount64() < i64Deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // ③ 남은 DB 작업을 처리하고 DB 스레드 종료
    for (auto& [iID, pDBManager] : *g_mapDBManager)
        pDBManager->Stop();

    // ④ 로직 워커 종료
    s_bServerRunning.store(false);
    g_pThreadManager->Join();
    Process(); // 남은 로직 처리

    // ⑤ 순환 참조 끊기
    m_pGameService->ReleaseService();
    m_pGameService = nullptr;

    g_pLobby = nullptr;
    g_pLogin = nullptr;
    g_pSessionManager = nullptr;
    g_pZone = nullptr;
    g_pSessionDataQueue = nullptr;
}

void GameServerApp::InitConsole()
{
    //to do : 서비스로 실행할것인지, 콘솔 모드로 실행할것인지 작업
    ::SetConsoleOutputCP(CP_UTF8);     // 콘솔이 출력 바이트를 UTF-8로 해석
    ::SetConsoleCP(CP_UTF8);           // 입력(exit 명령 등)도 UTF-8
    std::setlocale(LC_ALL, ".UTF8");   // wprintf 계열이 와이드 → UTF-8로 변환하도록
}

void GameServerApp::InitDB()
{
    XmlNode cRoot;
    XmlParser cParser;

    ASSERT_CRASH(cParser.ParseFromFile(L"Config/DBConfig.xml", OUT cRoot));

    Vector<XmlNode> vDatabases = cRoot.FindChildren(L"Database");
    for (XmlNode cDBNode : vDatabases)
    {
        int32 iDBID = cDBNode.GetInt32Attr(L"ID");
        int32 iDBThreadCount = cDBNode.GetInt32Attr(L"ThreadCount");

        //DB ID가 중복이면 크래시
        ASSERT_CRASH(g_mapDBManager->find(iDBID) == g_mapDBManager->end());

        DBManager* pDBManager = new DBManager();
        pDBManager->Init(cDBNode);

        if (g_mapDBManager->emplace(iDBID, pDBManager).second)
            pDBManager->Start(iDBThreadCount);
    }
}

void GameServerApp::InitContents()
{
    ClientPacketHandler::Init();
    g_pSessionDataQueue = MakeShared<SessionDataQueue>();
    g_pLogin = MakeShared<Login>();
    g_pLobby = MakeShared<Lobby>();
    g_pZone = MakeShared<Zone>();
    g_pSessionManager = MakeShared<PlayerSessionManager>();
}

void GameServerApp::StartNetwork()
{
    m_pGameService = MakeShared<ServerService>(
        NetworkAddress(L"0.0.0.0", 7878),
        MakeShared<IOCPCore>(),
        MakeShared<PlayerSession>,
        100
    );

    ASSERT_CRASH(m_pGameService->Start());
}

void GameServerApp::LaunchWorkers()
{
    s_bServerRunning.store(true);

    g_pThreadManager->Launch([this]() {
        LogicLoop();
    });

    const uint32 iWorkerCount = ThreadManager::GetCoreCount();
    for (uint32 i = 0; i < iWorkerCount; i++)
    {
        g_pThreadManager->Launch([this]() {
            WorkerLoop();
        });
    }
}

void GameServerApp::StartInputThread()
{
    //to do 별도 스레드로 키보드로 입력 받은 명령어 처리하게 하자.
    ::SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);

    // 콘솔 입력이 있을 때만 exit 명령 처리 (Jenkins에서는 EOF로 바로 끝나지만 서버는 계속 돔)
    std::thread cInputThread([]() {
        std::wstring strCmd;
        while (std::getline(std::wcin, strCmd))
        {
            if (strCmd == L"exit")
            {
                RequestShutdown();
                break;
            }
            else if (strCmd == L"crash")
                CRASH("TestCrash");
        }
        });
    cInputThread.detach();
}

void GameServerApp::WorkerLoop()
{
    while (s_bServerRunning)
        m_pGameService->GetIOCPCore()->Dispatch(10);
}

void GameServerApp::LogicLoop()
{
    while (s_bServerRunning)
    {
        const uint64 i64StartTick = ::GetTickCount64();
        Process();
        const uint64 i64Elapsed = ::GetTickCount64() - i64StartTick;
        if (i64Elapsed < LOGIC_TICK)
            std::this_thread::sleep_for(std::chrono::milliseconds(LOGIC_TICK - i64Elapsed));
    }
}

void GameServerApp::Process()
{
    l_i64EndTickCount = ::GetTickCount64() + WORKER_TICK;
    ThreadManager::DistributeReservedTasks();   // 타이머
    ThreadManager::DoGlobalTaskQueue();         // DB 결과
    ProcessSession();                           // 세션 데이터 처리
}

void GameServerApp::ProcessSession()
{
    Vector<SessionDataRef> vecDatas;
    g_pSessionDataQueue->PopAll(OUT vecDatas);

    for (const SessionDataRef& pData : vecDatas)
    {
        switch (pData->eType)
        {
        case ESessionData::Accept: ProcessAccept(pData->pSession); break;
        case ESessionData::Packet: ProcessPacket(pData); break;
        case ESessionData::Close:  ProcessClose(pData->pSession); break;
        }
    }
}

void GameServerApp::ProcessAccept(const PlayerSessionRef& pSession)
{
    if (pSession->IsConnected() == false)
        return;

    g_pSessionManager->Add(pSession);
}

void GameServerApp::ProcessPacket(const SessionDataRef& pData)
{
    if (pData->pSession->IsConnected() == false)
        return;

    PacketSessionRef pSession = pData->pSession;
    ClientPacketHandler::HandlePacket(pSession, pData->vecPacket.data(), static_cast<int32>(pData->vecPacket.size()));
}

void GameServerApp::ProcessClose(const PlayerSessionRef& pSession)
{
    const uint64 i64SessionID = pSession->GetSessionID();
    g_pZone->DoAsync([i64SessionID]() {
        g_pZone->Leave(i64SessionID);
    });
    g_pSessionManager->Remove(pSession);
}

void GameServerApp::MonitorLoop()
{
    ProcessMonitor cMonitor;
    uint64 i64NextReport = ::GetTickCount64() + 1000;

    CSVWriter cMonitorCSV;
    cMonitorCSV.Open(L"Monitor", "Sessions,ProcessCpu,SystemCpu,WorkingSetMem(MB),PrivateMem(MB),Handles");

    while (IsRequestShutdown() == false)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        if (::GetTickCount64() < i64NextReport)
            continue;
        i64NextReport += 1000;

        const ProcessUsage cUsage = cMonitor.Sample();
        g_pConsoleLog->WriteStdOut(Color::GREEN,
            L"[Monitor] Session %4d | CPU %5.1f%% (System %5.1f%%) | WorkingSet Memory %7.1f MB | Private Memory %7.1f MB | Handle %5u\n",
            m_pGameService->GetCurrentSessionCount(),
            cUsage.dProcessCpu, cUsage.dSystemCpu,
            cUsage.i64WorkingSet / (1024.0 * 1024.0),
            cUsage.i64PrivateBytes / (1024.0 * 1024.0),
            cUsage.iHandleCount);

        cMonitorCSV.WriteLine("%d,%.1f,%.1f,%.1f,%.1f,%u",
            m_pGameService->GetCurrentSessionCount(),
            cUsage.dProcessCpu, cUsage.dSystemCpu,
            cUsage.i64WorkingSet / (1024.0 * 1024.0),
            cUsage.i64PrivateBytes / (1024.0 * 1024.0),
            cUsage.iHandleCount);
    }


}

BOOL WINAPI GameServerApp::ConsoleCtrlHandler(DWORD dwType)
{
    // Ctrl+C, Ctrl+Break, 창 닫기, 로그오프/종료
    RequestShutdown();
    return TRUE;
}

Atomic<bool> GameServerApp::s_bShutdownRequested = false;
Atomic<bool> GameServerApp::s_bServerRunning = false;