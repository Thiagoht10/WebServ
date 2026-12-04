#ifndef WEBSERV_HPP
# define WEBSERV_HPP

#include <vector>
#include <set>
#include <iostream>
#include <sys/epoll.h>

namespace webserv
{
    class ServerConfig;
    class ListeningSocket;
    class ASocket;

    class SocketManager
    {
    private:
        std::set<ASocket*>  _sockets;
        std::set<ASocket*>  _toDestroy;
        int                 _epollfd;

        SocketManager(const SocketManager &); //not to implement
        SocketManager & operator=(const SocketManager &); //not to implement
        
    public:
        SocketManager();
        ~SocketManager();

        void    addSocket(ASocket* socket);
        void    rmSocket(ASocket* socket);
        int     modSocket(int fd, epoll_event *event);
        bool    empty();
        void    addToDestroy(ASocket* socket);
        void    flush();
    
        void    create_lis_sockets(std::vector<ServerConfig> &serversConfigs);
        void    handleEvents();

        std::ostream & print(std::ostream & o) const;
    };
    std::ostream & operator<<(std::ostream & o, const SocketManager & i);
}

#endif
