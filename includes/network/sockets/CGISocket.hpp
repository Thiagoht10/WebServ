#ifndef CGISOCKET_HPP
# define CGISOCKET_HPP

#include "ASocket.hpp"
#include <iostream>

namespace webserv
{
    class CGISocket : public ASocket
    {
    public:
        CGISocket(const ServerConfig& config, int socketFd);
        ~CGISocket();

        void handleEvent(Webserv &data, uint32_t events);
    
    private:
        CGISocket(const CGISocket &);
        CGISocket & operator=(const CGISocket &);
    };
    std::ostream & operator<<(std::ostream & o, const CGISocket & i);
}

#endif
