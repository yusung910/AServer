#pragma once
#include "pch.h"

class CrashDump
{
public:
    static void Install();

private:
    static LONG WINAPI OnUnhandledException(EXCEPTION_POINTERS* pExceptionPtrs);
    static DWORD WINAPI WriteDumpThread(LPVOID pParam);
    static bool WriteDump(EXCEPTION_POINTERS* pExceptionPtrs, DWORD dwThreadId);

    // CRT 에러 → 강제 크래시로 바꿔서 OnUnhandledException으로 모음
    static void InvalidParameterHandler(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t);
    static void PureCallHandler();
    static void SignalHandler(int iSignal);
};