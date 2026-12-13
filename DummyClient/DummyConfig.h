#pragma once
#include "pch.h"
#include "XmlParser.h"

enum class TestMode : uint8 { Ping, Chat };

struct DummyConfig
{
    std::wstring strIP = L"127.0.0.1";
    uint16       iPort = 7878;
    int32        iClientCount = 100;     // 총 접속 수
    int32        iRampPerSec = 500;     // 초당 신규 접속 수
    int32        iDurationSec = 60;      // 0이면 무한
    int32        iIntervalMs = 1000;    // 세션당 송신 주기
    int32        iThreadCount = 4;       // IOCP 워커 수
    TestMode     eMode = TestMode::Ping;
};

// exe가 있는 폴더 경로 (끝에 '\' 포함). 실행 위치(작업 디렉터리)와 무관
inline std::wstring GetExeDirectory()
{
    WCHAR szPath[MAX_PATH] = {};
    const DWORD iLen = ::GetModuleFileNameW(nullptr, szPath, MAX_PATH);
    std::wstring strPath(szPath, iLen);
    return strPath.substr(0, strPath.find_last_of(L"\\/") + 1);
}

// 실패하면 false를 반환. 이 경우 cCfg는 기본값 그대로 남는다
inline bool LoadConfigFromXml(const std::wstring& strPath, OUT DummyConfig& cCfg)
{
    XmlParser cParser; 
    XmlNode cRoot;

    try
    {
        if (cParser.ParseFromFile(strPath.c_str(), OUT cRoot) == false || cRoot.IsValid() == false)
            return false;
    }
    catch (const rapidxml::parse_error& e)   // 문법 오류, BOM 등
    {
        std::cout << "DummyConfig.xml parse error : " << e.what() << std::endl;
        return false;
    }
    Vector<XmlNode> vConfigs = cRoot.FindChildren(L"DummyConfig");
    for (XmlNode& cConfigNode : vConfigs)
    {
        bool bIsUse = cConfigNode.GetBoolAttr(L"IsUse");
        if (bIsUse == true)
        {
            cCfg.strIP = cConfigNode.GetStringAttr(L"IP", cCfg.strIP.c_str());   // wstring으로 복사됨
            cCfg.iPort = static_cast<uint16>(cConfigNode.GetInt32Attr(L"Port", cCfg.iPort));
            cCfg.iClientCount = cConfigNode.GetInt32Attr(L"ClientCount", cCfg.iClientCount);
            cCfg.iRampPerSec = cConfigNode.GetInt32Attr(L"RampPerSec", cCfg.iRampPerSec);
            cCfg.iDurationSec = cConfigNode.GetInt32Attr(L"DurationSec", cCfg.iDurationSec);
            cCfg.iIntervalMs = cConfigNode.GetInt32Attr(L"IntervalMs", cCfg.iIntervalMs);
            cCfg.iThreadCount = cConfigNode.GetInt32Attr(L"ThreadCount", cCfg.iThreadCount);
            cCfg.eMode = (::_wcsicmp(cConfigNode.GetStringAttr(L"Mode", L"Ping"), L"Chat") == 0)
                ? TestMode::Chat : TestMode::Ping;          // 대소문자 무시
        }
    }

    return true;
}

// 잘못된 값은 여기서 바로잡는다 (0으로 나누기, 무한 루프 방지)
inline void ValidateConfig(DummyConfig& cCfg)
{
    cCfg.iClientCount = std::max(1, cCfg.iClientCount);
    cCfg.iRampPerSec = std::max(1, cCfg.iRampPerSec);    // 0이면 ramp 목표가 영원히 0
    cCfg.iDurationSec = std::max(0, cCfg.iDurationSec);
    cCfg.iIntervalMs = std::max(10, cCfg.iIntervalMs);   // 틱(10ms)보다 짧으면 의미 없음
    cCfg.iThreadCount = std::clamp(cCfg.iThreadCount, 1, 64);
}

inline DummyConfig LoadDummyConfig()
{
    DummyConfig cCfg;
    const std::wstring strPath = GetExeDirectory() + L"DummyConfig.xml";

    if (LoadConfigFromXml(strPath, OUT cCfg) == false)
        std::wcout << L"[Warn] " << strPath << L" 로드 실패 → 기본값 사용" << std::endl;

    ValidateConfig(cCfg);
    return cCfg;
}