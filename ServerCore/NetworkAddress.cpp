#include "pch.h"
#include "NetworkAddress.h"

NetworkAddress::NetworkAddress(SOCKADDR_IN sockAddr) : _sockAddr(sockAddr)
{
    
}

NetworkAddress::NetworkAddress(std::wstring ip, uint16 port)
{
    ::memset(&_sockAddr, 0, sizeof(_sockAddr));
    _sockAddr.sin_family = AF_INET;
    _sockAddr.sin_addr = IPtoAddress(ip.c_str());
    _sockAddr.sin_port = ::htons(port);
}

std::wstring NetworkAddress::GetIPAddress()
{
    WCHAR buffer[100];
    ::InetNtopW(AF_INET, &_sockAddr.sin_addr, buffer, LEN32(buffer));
    return std::wstring(buffer);
}

IN_ADDR NetworkAddress::IPtoAddress(const WCHAR* ip)
{
    IN_ADDR address;
    //std::wstring 형태의 ip 주소값을 받아서 IN_ADDR로 변환한다.
    ::InetPtonW(AF_INET, ip, &address);
    return address;
}
