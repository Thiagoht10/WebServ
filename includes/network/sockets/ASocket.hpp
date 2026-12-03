#ifndef ASOCKET_HPP
# define ASOCKET_HPP

#include <iostream>
#include <sys/epoll.h>

namespace webserv
{
    class ServerConfig;
    class SocketManager;

    enum SocketType
    {
        LISTENING_SOCKET,
        CLIENT_SOCKET,
        CGI_SOCKET
    };

    class ASocket
    {
    protected:
        const SocketType    _type;
        const ServerConfig* _config;
        int                 _socketFd;
        struct epoll_event  _event;

    private:
        ASocket(const ASocket &); //not to implement
        ASocket & operator=(const ASocket &); //not to implement

    public:
        ASocket(SocketType type, const ServerConfig& config);
        virtual ~ASocket();

        virtual void handleEvent(SocketManager &manager, uint32_t event) = 0;

        const SocketType    getType() const;
        const ServerConfig* getConfig() const;
        int                 getFd() const;
        struct epoll_event& getEventRef();
    
        virtual std::ostream & print(std::ostream & o) const;
    };
    std::ostream & operator<<(std::ostream & o, const ASocket & i);
}

#endif
