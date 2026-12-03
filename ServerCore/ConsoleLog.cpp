#include "pch.h"
#include "ConsoleLog.h"

ConsoleLog::ConsoleLog()
{
	m_hStdOut = ::GetStdHandle(STD_OUTPUT_HANDLE);
	m_hStdErr = ::GetStdHandle(STD_ERROR_HANDLE);
}

ConsoleLog::~ConsoleLog()
{
}

void ConsoleLog::WriteStdOut(Color eColor, const WCHAR* szFormat, ...)
{
	if (szFormat == nullptr)
		return;

	SetColor(true, eColor);

	va_list vaArgs;
	va_start(vaArgs, szFormat);
	::vwprintf(szFormat, vaArgs);
	va_end(vaArgs);

	fflush(stdout);

	SetColor(true, Color::WHITE);
}

void ConsoleLog::WriteStdErr(Color eColor, const WCHAR* szFormat, ...)
{
	WCHAR szBuffer[BUFFER_SIZE];

	if (szFormat == nullptr)
		return;

	SetColor(false, eColor);

	va_list vaArgs;
	va_start(vaArgs, szFormat);
	::vswprintf_s(szBuffer, BUFFER_SIZE, szFormat, vaArgs);
	va_end(vaArgs);

	::fwprintf_s(stderr, szBuffer);
	fflush(stderr);

	SetColor(false, Color::WHITE);
}

void ConsoleLog::SetColor(bool bStdOut, Color eColor)
{
	static WORD s_arrColors[]
	{
		0,
		FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
		FOREGROUND_RED | FOREGROUND_INTENSITY,
		FOREGROUND_GREEN | FOREGROUND_INTENSITY,
		FOREGROUND_BLUE | FOREGROUND_INTENSITY,
		FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY
	};

	::SetConsoleTextAttribute(bStdOut ? m_hStdOut : m_hStdErr, s_arrColors[static_cast<int32>(eColor)]);
}