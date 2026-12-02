#include "pch.h"
#include "NetworkAddress.h"

NetworkAddress::NetworkAddress(SOCKADDR_IN cSockAddr) : m_cSockAddr(cSockAddr)
{
    
}

NetworkAddress::NetworkAddress(std::wstring sIp, uint16 iPort)
{
    ::memset(&m_cSockAddr, 0, sizeof(m_cSockAddr));
    m_cSockAddr.sin_family = AF_INET;
    m_cSockAddr.sin_addr = IPtoAddress(sIp.c_str());
    m_cSockAddr.sin_port = ::htons(iPort);
}

std::wstring NetworkAddress::GetIPAddress()
{
    WCHAR szBuffer[100];
    ::InetNtopW(AF_INET, &m_cSockAddr.sin_addr, szBuffer, LEN32(szBuffer));
    return std::wstring(szBuffer);
}

IN_ADDR NetworkAddress::IPtoAddress(const WCHAR* szIp)
{
    IN_ADDR cAddress;
    //std::wstring 형태의 ip 주소값을 받아서 IN_ADDR로 변환한다.
    ::InetPtonW(AF_INET, szIp, &cAddress);
    return cAddress;
}
