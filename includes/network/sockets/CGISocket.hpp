#ifndef CGISOCKET_HPP
# define CGISOCKET_HPP

#include "ASocket.hpp"
#include <iostream>

namespace webserv
{
    class CGISocket : public ASocket
    {
    private:
        CGISocket(const CGISocket &); //not to implement
        CGISocket & operator=(const CGISocket &); //not to implement
    
    public:
        CGISocket(const ServerConfig& config, int socketFd);
        ~CGISocket();

        void handleEvent(SocketManager &manager, uint32_t events);

        std::ostream & print(std::ostream & o) const;
    };
}

#endif
