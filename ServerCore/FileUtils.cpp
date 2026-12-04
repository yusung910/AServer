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

String FileUtils::Convert(const std::string& strSrc)
{
	String strResult;

	const int32 iSrcLen = static_cast<int32>(strSrc.size());
	if (iSrcLen == 0)
		return strResult;

	const int32 iResultLen = ::MultiByteToWideChar(CP_UTF8, 0, strSrc.data(), iSrcLen, nullptr, 0);
	strResult.resize(iResultLen);
	::MultiByteToWideChar(CP_UTF8, 0, strSrc.data(), iSrcLen, strResult.data(), iResultLen);

	return strResult;
}
