#include "pch.h"
#include "DummyStats.h"
#include <cstdio>
#include <cmath>

DummyStats g_cStats;

namespace
{
    constexpr int32 BUCKET_US = DummyStats::RTT_BUCKET_US;
    constexpr int32 BUCKET_COUNT = DummyStats::RTT_BUCKET_COUNT;
    using Hist = Array<uint64, BUCKET_COUNT + 1>;

    // 히스토그램에서 퍼센타일(ms) 구하기. p = 0.5(p50), 0.99(p99)
    double Percentile(const Hist& arrHist, uint64 i64Total, double dP)
    {
        if (i64Total == 0)
            return 0.0;

        uint64 i64Target = static_cast<uint64>(std::ceil(i64Total * dP));
        if (i64Target == 0)
            i64Target = 1;

        uint64 i64Acc = 0;
        for (int32 i = 0; i <= BUCKET_COUNT; i++)
        {
            i64Acc += arrHist[i];
            if (i64Acc >= i64Target)
                return (i + 1) * BUCKET_US / 1000.0;   // 칸의 위쪽 경계 = 보수적으로 크게 잡음
        }
        return (BUCKET_COUNT + 1) * BUCKET_US / 1000.0;
    }

    // 값이 들어 있는 마지막 칸 = max (ms)
    double MaxMs(const Hist& arrHist)
    {
        for (int32 i = BUCKET_COUNT; i >= 0; i--)
        {
            if (arrHist[i] != 0)
                return (i + 1) * BUCKET_US / 1000.0;
        }
        return 0.0;
    }
}

void DummyStats::Report(uint64 i64ElapsedSec)
{
    // 1) 구간 값 가져오기 + 0으로 리셋 (exchange는 읽기와 리셋을 한 번에 원자적으로 함)
    const uint64 i64Send = m_i64SendCount.exchange(0, std::memory_order_relaxed);
    const uint64 i64Recv = m_i64RecvCount.exchange(0, std::memory_order_relaxed);
    const uint64 i64RttSum = m_i64RttSumUs.exchange(0, std::memory_order_relaxed);
    const uint64 i64RttCnt = m_i64RttCount.exchange(0, std::memory_order_relaxed);

    Hist arrHist = {};
    for (int32 i = 0; i <= BUCKET_COUNT; i++)
    {
        arrHist[i] = m_arrRttHist[i].exchange(0, std::memory_order_relaxed);
        m_arrTotalHist[i] += arrHist[i];        // 2) 전체 누적
    }

    m_i64TotalSend += i64Send;
    m_i64TotalRecv += i64Recv;
    m_i64TotalRttSumUs += i64RttSum;
    m_i64TotalRttCount += i64RttCnt;

    // 3) 출력 (20줄마다 헤더를 다시 찍어 스크롤돼도 읽히게)
    if ((i64ElapsedSec - 1) % 20 == 0)
        std::printf("%6s %7s %7s %6s %9s %9s %8s %8s %8s\n",
            "Time", "Conn", "Login", "Fail", "Send/s", "Recv/s", "Avg(ms)", "p50(ms)", "p99(ms)");

    const double dAvg = i64RttCnt ? (i64RttSum / 1000.0) / i64RttCnt : 0.0;

    std::printf("%6llu %7d %7d %6d %9llu %9llu %8.2f %8.2f %8.2f\n",
        i64ElapsedSec,
        m_iConnected.load(), m_iLoggedIn.load(), m_iConnectFailed.load(),
        i64Send, i64Recv,
        dAvg,
        Percentile(arrHist, i64RttCnt, 0.50),
        Percentile(arrHist, i64RttCnt, 0.99));


    m_cCsv.WriteLine("%llu,%d,%d,%d,%llu,%llu,%.2f,%.2f,%.2f",
        i64ElapsedSec,
        m_iConnected.load(), m_iLoggedIn.load(), m_iConnectFailed.load(),
        i64Send, i64Recv,
        dAvg,
        Percentile(arrHist, i64RttCnt, 0.50),
        Percentile(arrHist, i64RttCnt, 0.99));
}

void DummyStats::PrintSummary()
{
    // 마지막 Report 이후 남은 구간 값도 포함시키고 싶으면 여기서 Report를 한 번 더 호출
    const double dAvg = m_i64TotalRttCount ? (m_i64TotalRttSumUs / 1000.0) / m_i64TotalRttCount : 0.0;

    std::printf("\n========== Summary ==========\n");
    std::printf("TotalSend  : %llu\n", m_i64TotalSend);
    std::printf("TotalRecv  : %llu\n", m_i64TotalRecv);
    std::printf("RTT Count  : %llu\n", m_i64TotalRttCount);
    std::printf("RTT Avg    : %.2f ms\n", dAvg);
    std::printf("RTT p50    : %.2f ms\n", Percentile(m_arrTotalHist, m_i64TotalRttCount, 0.50));
    std::printf("RTT p99    : %.2f ms\n", Percentile(m_arrTotalHist, m_i64TotalRttCount, 0.99));
    std::printf("RTT max    : %.2f ms%s\n", MaxMs(m_arrTotalHist),
        m_arrTotalHist[BUCKET_COUNT] ? " (200ms 초과 있음)" : "");
    std::printf("=============================\n");

    CSVWriter cSummary;
    if (cSummary.Open(L"DummySummary",
        "ClientCount,IntervalMs,Mode,TotalSend,TotalRecv,RttCount,AvgMs,P50Ms,P99Ms,MaxMs"))
    {
        cSummary.WriteLine("%d,%d,%s,%llu,%llu,%llu,%.2f,%.2f,%.2f,%.2f",
            m_iCfgClientCount, m_iCfgIntervalMs, m_szCfgMode,
            m_i64TotalSend, m_i64TotalRecv, m_i64TotalRttCount,
            dAvg,
            Percentile(m_arrTotalHist, m_i64TotalRttCount, 0.50),
            Percentile(m_arrTotalHist, m_i64TotalRttCount, 0.99),
            MaxMs(m_arrTotalHist));
    }
}

void DummyStats::OpenCsv(int32 iClientCount, int32 iIntervalMs, const char* szMode)
{
    m_iCfgClientCount = iClientCount;
    m_iCfgIntervalMs = iIntervalMs;
    m_szCfgMode = szMode;

    m_cCsv.Open(L"Dummy", "ElapsedSec,Conn,Login,Fail,SendPerSec,RecvPerSec,AvgMs,P50Ms,P99Ms");
}
