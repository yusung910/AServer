#pragma once
#include <string>

/*-----------------
	FileUtils
------------------*/

class FileUtils
{
public:
	static Vector<BYTE>		ReadFile(const WCHAR* szPath);
	static String			Convert(const std::string& strSrc);
};
