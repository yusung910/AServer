#pragma once
#include "pch.h"
#include "CSVWriter.h"
// =====================================================================================
// RTT (Round Trip Time, 왕복 지연 시간)
// -------------------------------------------------------------------------------------
//  클라이언트가 패킷을 보낸 순간부터, 그 패킷에 대한 서버 응답을 받은 순간까지 걸린 시간.
//
//   DummyClient                         GameServer
//   T1 = NowUs() ──── CSPingReq(clientTick = T1) ───▶ Handle_CSPingReq
//                                                     (clientTick 그대로 복사)
//   T2 = NowUs() ◀─── SCPingAck(clientTick = T1) ──── Send
//
//   RTT = T2 - T1
//
//  - 보낸 시각(T1)을 패킷에 담아 서버가 그대로 되돌려 주므로, 클라이언트가 세션마다
//    "언제 보냈는지"를 따로 저장할 필요가 없다.
//  - T1, T2 모두 같은 PC의 같은 시계(steady_clock)로 재므로 서버/클라 시계 차이와 무관하다.
//  - RTT에 포함되는 것:
//      클라 Send 큐 → 네트워크(왕복) → 서버 IOCP Recv → 패킷 파싱/핸들러 → 서버 Send
//      → 클라 IOCP Recv → 핸들러 호출까지의 대기 시간 전부.
//    즉 "서버가 바쁠수록(워커가 밀릴수록) 커지는 값"이라 서버 처리 능력의 지표로 쓴다.
//  - Ping 모드  : 서버가 바로 되돌려 주므로 순수 네트워크 + IOCP 처리 지연.
//    Chat 모드  : Lobby TaskQueue를 거쳐 전원에게 브로드캐스트되므로
//                 로직 큐 대기 + 브로드캐스트 비용까지 포함된다.
//
// 평균만 보면 안 되는 이유 (p50 / p99)
//  - 평균은 소수의 아주 느린 응답에 끌려가거나 반대로 그걸 가려 버린다.
//  - p50(중앙값) : 전체 응답을 빠른 순으로 줄 세웠을 때 50% 지점. "보통 유저의 체감".
//  - p99         : 99% 지점. 100번 중 가장 느린 1번 수준. "운 나쁜 유저의 체감",
//                  렉/튐 현상은 여기서 드러난다. 부하 테스트 결과표의 핵심 지표.
//  - max         : 측정 중 가장 느렸던 한 번. GC/스왑/락 경합 같은 순간 정지 확인용.
// =====================================================================================

// 현재 시각(마이크로초, 1us = 0.001ms). RTT 측정용 단조 증가 시계(시스템 시간 변경 영향 없음).
inline uint64 NowUs()
{
    using namespace std::chrono;
    return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
}

// =====================================================================================
// DummyStats : 부하 테스트 통계 수집기 (전역 g_cStats 하나를 모든 세션/스레드가 공유)
// -------------------------------------------------------------------------------------
//  - IOCP 워커 여러 개가 동시에 값을 올리므로 전부 Atomic + memory_order_relaxed
//    (카운트만 맞으면 되고 다른 변수와의 순서 보장은 필요 없으므로 가장 싼 relaxed 사용).
//  - Report()가 1초마다 구간 값을 exchange(0)로 가져가며 "초당 수치"를 만들고,
//    동시에 Total 누적값에 더해 두었다가 종료 시 PrintSummary()에서 전체 결과를 출력한다.
//
// [1초마다 출력되는 통계표 (Report) 항목]
//  Time      : 테스트 시작 후 경과 시간(초)
//  Conn      : 현재 연결된 세션 수 (m_iConnected)          → 목표 접속 수까지 올라가는지 확인
//  Login     : 로그인 성공한 세션 수 (m_iLoggedIn)          → DB 왕복까지 끝난 세션 수
//  Fail      : 접속 실패 누적 수 (m_iConnectFailed)         → 0이 아니면 서버 Accept 한계/backlog 문제
//  Send/s    : 지난 1초 동안 클라가 보낸 패킷 수            → 실제로 가한 부하량
//  Recv/s    : 지난 1초 동안 클라가 받은 패킷 수            → 서버가 처리해서 돌려준 양
//              (Ping 모드면 Send/s ~ Recv/s 가 정상. Recv/s가 뒤처지면 서버가 못 따라가는 중.
//               Chat 모드는 브로드캐스트라 Recv/s ~ Send/s × 로비 인원 이 된다)
//  Avg(ms)   : 지난 1초 구간의 평균 RTT
//  p50(ms)   : 지난 1초 구간의 RTT 중앙값
//  p99(ms)   : 지난 1초 구간의 RTT 99퍼센타일
//
// [종료 시 출력되는 요약 (PrintSummary) 항목]
//  Duration  : 총 측정 시간(초)
//  TotalSend / TotalRecv : 전체 송수신 패킷 수
//  Avg Send/s, Avg Recv/s: 전체 평균 초당 패킷 수 (= Total / Duration) → README "초당 패킷 수"
//  RTT Avg / p50 / p99 / max : 전체 구간 기준 지연 → README "평균 지연", "p99 지연"
//
// [히스토그램으로 p50/p99를 구하는 방법]
//  모든 RTT 값을 저장해 정렬하면 메모리/시간이 너무 든다. 대신 0.1ms 폭의 칸(버킷) 2001개를
//  두고 해당 칸의 개수만 +1 한다. 퍼센타일은 0번 칸부터 개수를 누적해 가다가
//  누적 개수가 전체의 50%(99%)를 넘는 칸의 위치 × 0.1ms 로 계산한다. (오차 최대 0.1ms)
// =====================================================================================
class DummyStats
{
public:
    enum
    {
        RTT_BUCKET_US = 100,    // 0.1ms 단위
        RTT_BUCKET_COUNT = 2000 // 0 ~ 200ms, 마지막 칸은 초과분
    };

    // 응답 하나를 받을 때마다 호출 (IOCP 워커 스레드에서 동시 호출됨)
    void AddRtt(uint64 i64RttUs)
    {
        const uint64 iIdx = std::min<uint64>(i64RttUs / RTT_BUCKET_US, RTT_BUCKET_COUNT);
        m_arrRttHist[iIdx].fetch_add(1, std::memory_order_relaxed);
        m_i64RttSumUs.fetch_add(i64RttUs, std::memory_order_relaxed);
        m_i64RttCount.fetch_add(1, std::memory_order_relaxed);
    }

    void Report(uint64 i64ElapsedSec);   // 1초마다 호출: exchange(0)로 구간 값 수집 + 누적
    void PrintSummary();                 // 종료 시 전체 평균/p50/p99/max

public:
    Atomic<int32>  m_iConnected = 0;     // 현재 연결 수   (OnConnected +1 / OnDisconnected -1)
    Atomic<int32>  m_iLoggedIn = 0;      // 로그인 성공 수 (SCLoginAck 성공 시 +1)
    Atomic<int32>  m_iConnectFailed = 0; // 접속 실패 누적 (ConnectEx 실패 시 +1)
    Atomic<uint64> m_i64SendCount = 0;   // 구간 송신 패킷 수 (Report에서 0으로 리셋)
    Atomic<uint64> m_i64RecvCount = 0;   // 구간 수신 패킷 수 (Report에서 0으로 리셋)

private:
    Atomic<uint64> m_i64RttSumUs = 0;    // 구간 RTT 합계(us)  → 평균 = 합계 / 개수
    Atomic<uint64> m_i64RttCount = 0;    // 구간 RTT 측정 개수
    Array<Atomic<uint64>, RTT_BUCKET_COUNT + 1> m_arrRttHist = {}; // 구간 히스토그램 (칸 = 0.1ms)

    // Report 스레드 전용 누적값 (atomic 불필요)
    Array<uint64, RTT_BUCKET_COUNT + 1> m_arrTotalHist = {};  // 전체 구간 히스토그램 → 최종 p50/p99/max
    uint64 m_i64TotalRttSumUs = 0;       // 전체 RTT 합계(us)
    uint64 m_i64TotalRttCount = 0;       // 전체 RTT 측정 개수
    uint64 m_i64TotalSend = 0;           // 전체 송신 패킷 수
    uint64 m_i64TotalRecv = 0;           // 전체 수신 패킷 수


public:
    void OpenCsv(int32 iClientCount, int32 iIntervalMs, const char* szMode);   // main에서 1회 호출

private:
    CSVWriter   m_cCsv;
    int32       m_iCfgClientCount = 0;      // 요약 파일에 테스트 조건으로 남김
    int32       m_iCfgIntervalMs = 0;
    const char* m_szCfgMode = "";
};

extern DummyStats g_cStats;
