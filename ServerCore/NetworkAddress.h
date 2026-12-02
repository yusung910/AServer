#pragma once

//----------------------------------------
//NetworkAddress
//----------------------------------------
class NetworkAddress
{
public:
    NetworkAddress() = default;
    NetworkAddress(SOCKADDR_IN cSockAddr);
    NetworkAddress(std::wstring sIp, uint16 iPort);

    SOCKADDR_IN& GetSockAddr() { return m_cSockAddr; }
    std::wstring GetIPAddress();
    uint16 GetPort() { return ::ntohs(m_cSockAddr.sin_port); }

public:
    static IN_ADDR IPtoAddress(const WCHAR* szIp);

private:

    SOCKADDR_IN m_cSockAddr = {};
};

