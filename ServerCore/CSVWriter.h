#pragma once
#include <cstdio>

/*-----------------
        CsvWriter
        - exe폴더\Log\<접두사>_<날짜>_<시각>.csv 에 한 줄씩 기록
        - 각 줄 맨 앞에 로컬 시각(Time) 열을 자동으로 붙임
        - 한 스레드에서만 사용 (내부 동기화 없음)
------------------*/
class CSVWriter
{
public:
    CSVWriter() = default;
    ~CSVWriter() { Close(); }
    CSVWriter(const CSVWriter&) = delete;
    CSVWriter& operator=(const CSVWriter&) = delete;

    bool    Open(const WCHAR* szPrefix, const char* szHeader);      // szHeader: Time을 뺀 나머지 열 이름
    void    WriteLine(const char* szFormat, ...);
    void    Close();

private:
    FILE* m_pFile = nullptr;
};

