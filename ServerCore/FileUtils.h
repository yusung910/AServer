#pragma once
#include <string>

/*-----------------
	FileUtils
------------------*/

class FileUtils
{
public:
	static Vector<BYTE> ReadFile(const WCHAR* szPath);
    static std::wstring GetExeDirectory(); // .exe가 있는 디렉터리(끝에 \ 없음)

};
