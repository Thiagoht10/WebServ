#ifndef ASOCKET_HPP
# define ASOCKET_HPP

#include <iostream>
#include <sys/epoll.h>

namespace webserv
{
    class ServerConfig;
    class Webserv;

    enum SocketType
    {
        LISTENING_SOCKET,
        CLIENT_SOCKET,
        CGI_SOCKET
    };

    class ASocket
    {
    protected:
        const ServerConfig* _config;
        const SocketType    _type;
        const int           _socketFd;
        struct epoll_event  _event;

    public:
        ASocket(const ServerConfig& config, SocketType type, int socketFd);
        virtual ~ASocket();

        virtual void handleEvent(Webserv &data, uint32_t events) = 0;

        const ServerConfig* getConfig() const;
        SocketType          getType() const;
        int                 getFd() const;
        struct epoll_event& getEvent();
    
    private:
        ASocket(const ASocket &);
        ASocket & operator=(const ASocket &);
    };
    std::ostream & operator<<(std::ostream & o, const ASocket & i);
}

#endif
