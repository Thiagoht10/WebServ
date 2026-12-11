#ifndef WEBSERV_HPP
# define WEBSERV_HPP

#include <vector>
#include <set>
#include <map>
#include <iostream>
#include <sys/epoll.h>
#include <csignal>

namespace webserv
{
    class ServerConfig;
    class ASocket;
    class ListeningSocket;
    class ClientSocket;
    class CGISocket;

    class SocketManager
    {
    private:
        int                             _epollfd;
        static volatile sig_atomic_t    _sigChld;
        std::map<int, ListeningSocket*> _lisSockets;
        std::map<int, ClientSocket*>    _cliSockets;
        std::map<int, CGISocket*>       _cgiSockets;
        std::set<ASocket*>              _toDestroy;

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

        static void handle_sigChld(int sig);
        void        deal_sigChld();

        std::ostream & print(std::ostream & o) const;
    };
    std::ostream & operator<<(std::ostream & o, const SocketManager & i);
}

#endif
