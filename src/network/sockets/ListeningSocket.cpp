#include "SocketManager.hpp"
#include "ListeningSocket.hpp"
#include "ClientSocket.hpp"
#include "ServerConfig.hpp"
#include "helpersAuto.hpp"
#include <sys/socket.h>
#include <netdb.h>
#include <cstring>
#include <exception>
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>

namespace
{
}

namespace webserv
{
    ListeningSocket::ListeningSocket(ServerConfig& config, ListenAddress& addr)
        : ASocket(LISTENING_SOCKET, config)
        , _addr(addr)
    {
        struct addrinfo hints;
        AutoAiPtr res;
        AutoFd sockfd;
        int temp;

        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_flags = AI_PASSIVE;
    
        if ((temp = getaddrinfo(_addr.host.c_str(), _addr.port.c_str(), &hints, &res.ptr)) != 0)
            throw std::runtime_error("ListeningSocket construct getaddrinfo: " + std::string(gai_strerror(temp)));
        if ((sockfd.fd = socket(res.ptr->ai_family, res.ptr->ai_socktype, res.ptr->ai_protocol)) == -1)
            throw std::runtime_error("ListeningSocket construct socket: " + std::string(strerror(errno)));
        temp = 1;
        if (setsockopt(sockfd.fd, SOL_SOCKET, SO_REUSEADDR, &temp, sizeof(temp)) == -1)
            throw std::runtime_error("ListeningSocket construct setsockopt: " + std::string(strerror(errno)));
        if ((temp = fcntl(sockfd.fd, F_GETFL, 0)) == -1)
            throw std::runtime_error("ListeningSocket construct fcntl get: " + std::string(strerror(errno)));
        if (fcntl(sockfd.fd, F_SETFL, temp | O_NONBLOCK | FD_CLOEXEC) == -1)
            throw std::runtime_error("ListeningSocket construct fcntl set: " + std::string(strerror(errno)));
        if (bind(sockfd.fd, res.ptr->ai_addr, res.ptr->ai_addrlen) == -1)
            throw std::runtime_error("ListeningSocket construct bind: " + std::string(strerror(errno)));
        if (listen(sockfd.fd, 10) == -1)
            throw std::runtime_error("ListeningSocket construct listen: " + std::string(strerror(errno)));
    
        _socketFd = sockfd.release();
        _event.events = EPOLLIN;
    }
    ListeningSocket::~ListeningSocket() {}
    void ListeningSocket::handleEvent(SocketManager &manager, uint32_t event)
    {
        try
        {
            if (event & (EPOLLERR | EPOLLHUP))
            {
                manager.addToDestroy(this);
                throw std::runtime_error("EPOLLERR | EPOLLHUP");
            }
            else if (event & EPOLLIN)
            {
                AutoSocketPtr socket(new ClientSocket(*_config, _socketFd));
                manager.addSocket(static_cast<ASocket*>(socket.ptr));
                socket.release();
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "ListeningSocket Event error: " << std::string(e.what()) << std::endl;
        }
    }

    std::ostream & ListeningSocket::print(std::ostream & o) const
    {
        return o
            << "ListeningSocket:" << std::endl
            << " _type: " << _type << std::endl
            << "_socketFd: " << _socketFd << std::endl
            << "_addr: " << _addr.host << ":" << _addr.port << std::endl;
    }
}
