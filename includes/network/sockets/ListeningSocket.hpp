#ifndef LISTENINGSOCKET_HPP
# define LISTENINGSOCKET_HPP

#include "ModuleInterfaces.hpp"
#include "ServerConfig.hpp"
#include "ASocket.hpp"
#include <iostream>
#include <set>

namespace webserv
{
    class ListeningSocket : public ASocket
    {
    private:
        ListeningSocket(const ListeningSocket &); //not to implement
        ListeningSocket & operator=(const ListeningSocket &); //not to implement
    
        ListenAddress _addr;
    
    public:
        ListeningSocket(ServerConfig& config, ListenAddress& addr);
        ~ListeningSocket();

        void handleEvent(SocketManager &manager, uint32_t event);

        std::ostream & print(std::ostream & o) const;
    };

}

#endif
