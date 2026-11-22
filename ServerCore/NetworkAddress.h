#pragma once

//----------------------------------------
//NetworkAddress
//----------------------------------------
class NetworkAddress
{
public:
    NetworkAddress() = default;
    NetworkAddress(SOCKADDR_IN sockAddr);
    NetworkAddress(std::wstring ip, uint16 port);

    SOCKADDR_IN& GetSockAddr() { return _sockAddr; }
    std::wstring GetIPAddress();
    uint16 GetPort() { return ::ntohs(_sockAddr.sin_port); }

public:
    static IN_ADDR IPtoAddress(const WCHAR* ip);

private:

    SOCKADDR_IN _sockAddr = {};
};

