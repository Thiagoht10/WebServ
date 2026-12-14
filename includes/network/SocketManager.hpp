#ifndef WEBSERV_HPP
# define WEBSERV_HPP

# include <map>
# include <set>
# include <vector>
# include <iostream>
# include <csignal>
# include <sys/epoll.h>

# define EVENTS_PER_LOOP SOMAXCONN
# define CLIENTS_SOFT_LIMIT 2000
# define CLIENTS_HARD_LIMIT 3000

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
        void    addToDestroy(ASocket* socket);
        void    flush();
        bool    isEmpty();
    
        void    create_lis_sockets(std::vector<ServerConfig> &serversConfigs);
        void    handleEvents();

        static void handle_sigChld(int sig);
        void        deal_sigChld();
    
		class MessageException : public std::runtime_error
		{
            public:
            MessageException(const std::string& msg);
            const char *what() const throw();
        };
		class MemoryException : public std::runtime_error
		{
            public:
            MemoryException(const std::string& msg);
            const char *what() const throw();
        };
		class CriticalException : public std::runtime_error
		{
            public:
            CriticalException(const std::string& msg);
            const char *what() const throw();
        };

        std::ostream & print(std::ostream & o) const;
    };
    std::ostream & operator<<(std::ostream & o, const SocketManager & i);
}

#endif
