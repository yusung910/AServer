#pragma once

/*---------------
	ConsoleLog
----------------*/

enum class Color
{
	BLACK,
	WHITE,
	RED,
	GREEN,
	BLUE,
	YELLOW,
};

class ConsoleLog
{
	enum { BUFFER_SIZE = 4096 };

public:
	ConsoleLog();
	~ConsoleLog();

public:
	void		WriteStdOut(Color eColor, const WCHAR* szFormat, ...);
	void		WriteStdErr(Color eColor, const WCHAR* szFormat, ...);

protected:
	void		SetColor(bool bStdOut, Color eColor);

private:
	HANDLE		m_hStdOut;
	HANDLE		m_hStdErr;
};