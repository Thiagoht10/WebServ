#include "Webserv.hpp"
#include "CGISocket.hpp"
#include "ServerConfig.hpp"
#include <netdb.h>
#include <iostream>

namespace
{
}

namespace webserv
{
    CGISocket::CGISocket(const ServerConfig& config, int socketFd)
        : ASocket(config, CGI_SOCKET, socketFd) {}
    CGISocket::~CGISocket() {}
    void CGISocket::handleEvent(Webserv &data, uint32_t events)
    {(void)data;(void)events;}
}
