#include "Webserv.hpp"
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

namespace
{
}

namespace webserv
{
    ListeningSocket::ListeningSocket(const ServerConfig& config, int socketFd)
        : ASocket(config, LISTENING_SOCKET, socketFd)
    {
        _event.events = EPOLLIN;
    }
    ListeningSocket::~ListeningSocket() {}
    void ListeningSocket::handleEvent(Webserv &data, uint32_t events)
    {
        if (events & (EPOLLERR | EPOLLHUP))
        {
            data.rmSocket(this);
            delete this;
            // throw or cerr or nothing?
        }
        else if (events & EPOLLIN)
        {
            struct sockaddr_storage their_addr;
            socklen_t addr_size = sizeof(their_addr);
            AutoFd sockfd;

            if ((sockfd.fd = accept(_socketFd, (struct sockaddr *)&their_addr, &addr_size)) == -1)
                throw std::runtime_error("accept: " + std::string(strerror(errno)));
            if (fcntl(sockfd.fd, F_SETFL, O_NONBLOCK) == -1)
                throw std::runtime_error("fcntl: " + std::string(strerror(errno)));
            AutoSocketPtr socket(new ClientSocket(*_config, sockfd.fd));
            sockfd.release();
            (static_cast<ClientSocket*>(socket.ptr))->their_addr = their_addr;
            (static_cast<ClientSocket*>(socket.ptr))->addr_size = addr_size;
            data.addSocket(static_cast<ASocket*>(socket.ptr));
            socket.release();
        }
    }


    void create_lis_sockets(Webserv &data)
    {
        try
        {
            struct addrinfo hints;
            AutoAiPtr res;
            AutoFd sockfd;
            int status;

            memset(&hints, 0, sizeof(hints));
            hints.ai_family = AF_INET;
            hints.ai_socktype = SOCK_STREAM;
            hints.ai_flags = AI_PASSIVE;

            std::vector<ServerConfig>::iterator it;
            for (it = data.servers.begin(); it != data.servers.end(); ++it)
            {
                std::vector<ListenAddress>::iterator it2;
                for (it2 = it->listeners.begin(); it2 != it->listeners.end(); ++it2)
                {
                    if ((status = getaddrinfo(it2->host.c_str(), it2->port.c_str(), &hints, &res.ptr)) != 0)
                        throw std::runtime_error("getaddrinfo: " + std::string(gai_strerror(status)));
                    if ((sockfd.fd = socket(res.ptr->ai_family, res.ptr->ai_socktype, res.ptr->ai_protocol)) == -1)
                        throw std::runtime_error("socket: " + std::string(strerror(errno)));
                    if (fcntl(sockfd.fd, F_SETFL, O_NONBLOCK) == -1)
                        throw std::runtime_error("fcntl: " + std::string(strerror(errno)));
                    if (bind(sockfd.fd, res.ptr->ai_addr, res.ptr->ai_addrlen) == -1)
                        throw std::runtime_error("bind: " + std::string(strerror(errno)));
                    if (listen(sockfd.fd, 10) == -1)
                        throw std::runtime_error("listen: " + std::string(strerror(errno)));
                    AutoSocketPtr socket(new ListeningSocket(*it, sockfd.fd));
                    sockfd.release();
                    data.addSocket(static_cast<ASocket*>(socket.ptr));
                    socket.release();
                }
            }
        }
        catch (const std::exception& e)
        {
            throw std::runtime_error("create_lis_sockets: " + std::string(e.what()));
        }
    }
}
