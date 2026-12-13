#include "pch.h"
#include "CSVWriter.h"
#include "FileUtils.h"
#include <cstdarg>
#include <share.h>

bool CSVWriter::Open(const WCHAR* szPrefix, const char* szHeader)
{
    Close();

    const std::wstring strDir = FileUtils::GetExeDirectory() + L"\\Log";
    ::CreateDirectoryW(strDir.c_str(), nullptr);    // 이미 있으면 실패해도 무관

    SYSTEMTIME st;
    ::GetLocalTime(&st);

    WCHAR szPath[MAX_PATH] = {};
    ::swprintf_s(szPath, L"%s\\%s_%04d%02d%02d_%02d%02d%02d.csv",
        strDir.c_str(), szPrefix,
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    // _wfopen_s는 다른 프로세스가 못 열게 막으므로, 쓰기만 막는 _wfsopen 사용
    // → 테스트 중에도 엑셀/메모장으로 열어볼 수 있음
    m_pFile = ::_wfsopen(szPath, L"w", _SH_DENYWR);
    if (m_pFile == nullptr)
        return false;

    std::fprintf(m_pFile, "Time,%s\n", szHeader);
    std::fflush(m_pFile);
    return true;
}

void CSVWriter::WriteLine(const char* szFormat, ...)
{
    if (m_pFile == nullptr)
        return;

    SYSTEMTIME st;
    ::GetLocalTime(&st);
    std::fprintf(m_pFile, "%04d-%02d-%02d %02d:%02d:%02d.%03d,",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

    va_list vaArgs;
    va_start(vaArgs, szFormat);
    std::vfprintf(m_pFile, szFormat, vaArgs);
    va_end(vaArgs);

    std::fputc('\n', m_pFile);
    std::fflush(m_pFile);   // 크래시가 나도 직전 줄까지 남도록
}

void CSVWriter::Close()
{
    if (m_pFile == nullptr)
        return;

    std::fclose(m_pFile);
    m_pFile = nullptr;
}
