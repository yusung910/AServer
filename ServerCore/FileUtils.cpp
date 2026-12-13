#include "pch.h"
#include "FileUtils.h"
#include <filesystem>
#include <fstream>

/*-----------------
	FileUtils
------------------*/

Vector<BYTE> FileUtils::ReadFile(const WCHAR* szPath)
{
	Vector<BYTE> vBytes;

	std::filesystem::path cFilePath{ szPath };
	std::error_code cErrorCode;
	const uintmax_t iFileSize = std::filesystem::file_size(cFilePath, cErrorCode);
	if (cErrorCode || iFileSize == 0)
		return vBytes;

	vBytes.resize(static_cast<size_t>(iFileSize));

	std::ifstream cInputStream(cFilePath, std::ios::binary);
	cInputStream.read(reinterpret_cast<char*>(vBytes.data()), static_cast<std::streamsize>(iFileSize));

	return vBytes;
}

std::wstring FileUtils::GetExeDirectory()
{
    WCHAR szPath[MAX_PATH] = {};
    ::GetModuleFileNameW(nullptr, szPath, MAX_PATH);
    return std::filesystem::path(szPath).parent_path().wstring();
}

