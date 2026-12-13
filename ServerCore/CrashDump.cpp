#include "pch.h"
#include "CrashDump.h"
#include <DbgHelp.h>      // windows.h 뒤에 와야 함 (pch에서 이미 포함)
#include <csignal>
#pragma comment(lib, "Dbghelp.lib")

namespace
{
    WCHAR s_szDumpDir[MAX_PATH] = {};
    WCHAR s_szAppName[MAX_PATH] = {};
    Atomic<bool> s_bDumping = false;

    struct DumpParam
    {
        EXCEPTION_POINTERS* pExceptionPtrs;
        DWORD dwThreadId;
    };
}

void CrashDump::Install()
{
    WCHAR szExePath[MAX_PATH] = {};
    ::GetModuleFileNameW(nullptr, szExePath, MAX_PATH);

    WCHAR* pSlash = ::wcsrchr(szExePath, L'\\');
    const WCHAR* pFileName = pSlash ? pSlash + 1 : szExePath;
    ::wcscpy_s(s_szAppName, pFileName);
    if (WCHAR* pDot = ::wcsrchr(s_szAppName, L'.'))
        *pDot = L'\0';

    if (pSlash)
        *pSlash = L'\0';
    ::swprintf_s(s_szDumpDir, L"%s\\Dump", szExePath);
    ::CreateDirectoryW(s_szDumpDir, nullptr);   // 이미 있으면 실패해도 상관없음

    ::SetUnhandledExceptionFilter(OnUnhandledException);

    _set_invalid_parameter_handler(InvalidParameterHandler);
    _set_purecall_handler(PureCallHandler);

    // abort() 시 WER 창을 띄우거나 fast fail로 바로 죽지 않고 SIGABRT로 오게 함
    // (처리 안 된 C++ 예외 → std::terminate → abort → SIGABRT 경로도 여기서 잡힘)
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    ::signal(SIGABRT, SignalHandler);
}

LONG __stdcall CrashDump::OnUnhandledException(EXCEPTION_POINTERS* pExceptionPtrs)
{
    // 덤프는 하나만 씀. 늦게 온 스레드는 첫 스레드가 프로세스를 끝낼 때까지 대기
    if (s_bDumping.exchange(true))
        ::Sleep(INFINITE);

    DumpParam cParam{ pExceptionPtrs, ::GetCurrentThreadId() };

    // 스택 오버플로 대비: 새 스레드(새 스택)에서 덤프를 씀
    HANDLE hThread = ::CreateThread(nullptr, 0, WriteDumpThread, &cParam, 0, nullptr);
    if (hThread != nullptr)
    {
        ::WaitForSingleObject(hThread, INFINITE);
        ::CloseHandle(hThread);
    }
    else
    {
        WriteDump(pExceptionPtrs, cParam.dwThreadId);
    }
    // 정리 루틴을 타지 않고 즉시 종료 (힙/락이 깨진 상태에서 ExitProcess는 멈출 수 있음)
    ::TerminateProcess(::GetCurrentProcess(), pExceptionPtrs->ExceptionRecord->ExceptionCode);

    return EXCEPTION_EXECUTE_HANDLER;   // 프로세스 종료
}

DWORD __stdcall CrashDump::WriteDumpThread(LPVOID pParam)
{
    DumpParam* pDumpParam = static_cast<DumpParam*>(pParam);
    WriteDump(pDumpParam->pExceptionPtrs, pDumpParam->dwThreadId);
    return 0;
}

bool CrashDump::WriteDump(EXCEPTION_POINTERS* pExceptionPtrs, DWORD dwThreadId)
{
    // 크래시 경로에서는 힙을 쓰지 않음 (힙이 손상됐을 수 있음) → 스택 버퍼만 사용
    SYSTEMTIME st;
    ::GetLocalTime(&st);

    WCHAR szPath[MAX_PATH] = {};
    ::swprintf_s(szPath, L"%s\\%s_%04d%02d%02d_%02d%02d%02d_%lu.dmp",
        s_szDumpDir, s_szAppName,
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
        ::GetCurrentProcessId());

    HANDLE hFile = ::CreateFileW(szPath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    MINIDUMP_EXCEPTION_INFORMATION cExceptionInfo;
    cExceptionInfo.ThreadId = dwThreadId;
    cExceptionInfo.ExceptionPointers = pExceptionPtrs;
    cExceptionInfo.ClientPointers = FALSE;

    // 콜스택 + 전역 변수 + 포인터가 가리키는 메모리 일부 (수십 MB)
    // 객체 상태까지 전부 보려면 MiniDumpWithFullMemory (메모리 풀 크기만큼 커짐)
    const MINIDUMP_TYPE eType = static_cast<MINIDUMP_TYPE>(
        MiniDumpWithDataSegs |
        MiniDumpWithHandleData |
        MiniDumpWithThreadInfo |
        MiniDumpWithUnloadedModules |
        MiniDumpWithIndirectlyReferencedMemory);

    const BOOL bResult = ::MiniDumpWriteDump(::GetCurrentProcess(), ::GetCurrentProcessId(), hFile,
        eType, pExceptionPtrs ? &cExceptionInfo : nullptr, nullptr, nullptr);

    ::CloseHandle(hFile);
    return bResult == TRUE;
}

void CrashDump::InvalidParameterHandler(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t)
{
    CRASH("InvalidParameter");
}

void CrashDump::PureCallHandler()
{
    CRASH("PureCall");
}

void CrashDump::SignalHandler(int)
{
    CRASH("Abort");
}
