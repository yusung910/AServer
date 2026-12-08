#pragma once
class StringUtils
{
public:
    static std::string ToUtf8(std::wstring_view svSrc);
    static String ToUtf8(const std::string& strSrc);
};


