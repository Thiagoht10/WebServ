#ifndef CGISOCKET_HPP
# define CGISOCKET_HPP

#include "ASocket.hpp"
#include <iostream>

namespace webserv
{
    class CGISocket : public ASocket
    {
    private:
        int     _pid;
        bool    _pidValid;
        ClientSocket*   _client;

        CGISocket(const CGISocket &); //not to implement
        CGISocket & operator=(const CGISocket &); //not to implement
    
    public:
        CGISocket(ServerConfig& config, CgiJob info, ClientSocket* client);
        ~CGISocket();

        void handleEvent(SocketManager &manager, uint32_t events);
        void readOut(SocketManager &manager);
        void finish(SocketManager &manager);

        int     getPid();
        void    onExit(int waitStatus);

        std::ostream & print(std::ostream & o) const;
    };
}

#endif
