#include "pch.h"
#include "StringUtils.h"

std::string StringUtils::ToUtf8(std::wstring_view svSrc)
{
    std::string strResult;
    if (svSrc.empty())
        return strResult;

    const int32 iSrcLen = static_cast<int32>(svSrc.size());


    const int32 iResultLen = ::WideCharToMultiByte(CP_UTF8, 0, svSrc.data(), iSrcLen,
        nullptr, 0, nullptr, nullptr);

    strResult.resize(iResultLen);
    ::WideCharToMultiByte(CP_UTF8, 0, svSrc.data(), iSrcLen,
        strResult.data(), iResultLen, nullptr, nullptr);
    return strResult;
}


String StringUtils::ToUtf8(const std::string& strSrc)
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
