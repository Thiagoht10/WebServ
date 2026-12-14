#include "ASocket.hpp"
#include "ListeningSocket.hpp"
#include "ClientSocket.hpp"
#include "CGISocket.hpp"
#include "SocketManager.hpp"
#include "ServerConfig.hpp"
#include "helpersAuto.hpp"
#include <exception>
#include <cstring>
#include <unistd.h>
#include <sys/epoll.h>
#include <cerrno>
#include <sys/types.h>
#include <sys/wait.h>

namespace
{
}

namespace webserv
{
    volatile sig_atomic_t SocketManager::_sigChld = 0;
    SocketManager::SocketManager()
    {
        if ((_epollfd = epoll_create1(0)) == -1)
            throw std::runtime_error("Unnable to create epoll: " + std::string(strerror(errno)));
    }
    SocketManager::~SocketManager()
    {
        std::map<int, ListeningSocket*>::const_iterator it;
        std::map<int, ClientSocket*>::const_iterator it2;
        std::map<int, CGISocket*>::const_iterator it3;
        for (it = _lisSockets.begin(); it != _lisSockets.end(); ++it)
            delete it->second;
        for (it2 = _cliSockets.begin(); it2 != _cliSockets.end(); ++it2)
            delete it2->second;
        for (it3 = _cgiSockets.begin(); it3 != _cgiSockets.end(); ++it3)
            delete it3->second;
        close(_epollfd);
    }

    void SocketManager::addSocket(ASocket* socket)
    {
        if(epoll_ctl(_epollfd, EPOLL_CTL_ADD, socket->getFd(), &socket->getEventRef()) == -1)
            throw std::runtime_error("epoll_ctl add: " + std::string(strerror(errno)));
        try
        {
            if (socket->getType() == LISTENING_SOCKET)
                _lisSockets.insert(std::make_pair(socket->getFd(), dynamic_cast<ListeningSocket*>(socket)));
            else if (socket->getType() == CLIENT_SOCKET)
            {
                if (_cliSockets.size() >= CLIENTS_HARD_LIMIT)
                    throw std::runtime_error("too many clients");
                _cliSockets.insert(std::make_pair(socket->getFd(), dynamic_cast<ClientSocket*>(socket)));
                if (_cliSockets.size() >= CLIENTS_SOFT_LIMIT)
                    dynamic_cast<ClientSocket*>(socket)->makeError(*this, 429);
            }
            else if (socket->getType() == CGI_SOCKET)
                _cgiSockets.insert(std::make_pair(dynamic_cast<CGISocket*>(socket)->getPid(), dynamic_cast<CGISocket*>(socket)));
        }
        catch (const std::exception& e)
        {
            rmSocket(socket);
            throw std::runtime_error("_sockets insert: " + std::string(e.what()));
        }
    }
    void SocketManager::rmSocket(ASocket* socket)
    {
        epoll_ctl(_epollfd, EPOLL_CTL_DEL, socket->getFd(), NULL);
        if (socket->getType() == LISTENING_SOCKET)
            _lisSockets.erase(socket->getFd());
        else if (socket->getType() == CLIENT_SOCKET)
            _cliSockets.erase(socket->getFd());
        else if (socket->getType() == CGI_SOCKET)
            _cgiSockets.erase(dynamic_cast<CGISocket*>(socket)->getPid());
    }
    int SocketManager::modSocket(int fd, epoll_event *event)
        {return (epoll_ctl(_epollfd, EPOLL_CTL_MOD, fd, event));}
    void SocketManager::addToDestroy(ASocket* socket)
    {
        try
            {_toDestroy.insert(socket);}
        catch (const std::exception& e)
            {throw std::runtime_error("_toDestroy insert: " + std::string(e.what()));}
    }
    void SocketManager::flush()
    {        
        std::set<ASocket*>::const_iterator it;
        for (it = _toDestroy.begin(); it != _toDestroy.end(); ++it)
        {
            rmSocket(*it);
            delete *it;
        }
        _toDestroy.clear();
    }
    bool SocketManager::isEmpty()
        {return (_lisSockets.empty() && _cliSockets.empty() &&_cgiSockets.empty());}

    void SocketManager::create_lis_sockets(std::vector<ServerConfig> &serversConfigs)
    {
        std::vector<ServerConfig>::iterator it;
        for (it = serversConfigs.begin(); it != serversConfigs.end(); ++it)
        {
            std::vector<ListenAddress>::iterator it2;
            for (it2 = it->listeners.begin(); it2 != it->listeners.end(); ++it2)
            {
                try
                {
                    AutoSocketPtr socket(new ListeningSocket(*it, *it2));
                    addSocket(static_cast<ASocket*>(socket.ptr));
                    socket.release();
                }
                catch (const std::exception& e)
                {
                    throw std::runtime_error("create_lis_sockets: " + std::string(e.what()));
                }
            }
        }
    }

    void SocketManager::handleEvents()
    {
        static struct epoll_event   events[EVENTS_PER_LOOP];
        webserv::ASocket*           socket;
        int                         n;
    
        if ((n = epoll_wait(_epollfd, events, EVENTS_PER_LOOP, -1)) == -1)
        {
            if (errno != EINTR)
                throw CriticalException("Epoll_wait error: " + std::string(strerror(errno)));
            return ;
        }
        for (int i = 0; i < n; i++)
        {
            try
            {
                socket = static_cast<webserv::ASocket*>(events[i].data.ptr);
                socket->handleEvent(*this, events[i].events);
            }
            catch (const MessageException& e)
                {std::cerr << "handle_event: " << e.what() << std::endl;}
            catch (const MemoryException& e)
            {
                std::cerr << "handle_event: " << e.what() << std::endl;
                //memoryCleanup();
            }
            catch (const CriticalException& e)
                {throw CriticalException("handle_event: " + std::string(e.what()));}
        }
        flush();
        if (_sigChld) deal_sigChld();

    }

    void SocketManager::handle_sigChld(int sig) {(void)sig; _sigChld = 1;}
    void SocketManager::deal_sigChld()
    {
        int status;
        pid_t result;
        std::map<int, CGISocket*>::const_iterator it;

        _sigChld = 0;
        while ((result = waitpid(-1, &status, WNOHANG)) > 0)
            if ((it = _cgiSockets.find(result)) != _cgiSockets.end())
                it->second->onExit(*this, status);
    }

    SocketManager::MessageException::MessageException(const std::string& msg)
        : std::runtime_error(msg) {}
    SocketManager::MemoryException::MemoryException(const std::string& msg)
        : std::runtime_error(msg) {}
    SocketManager::CriticalException::CriticalException(const std::string& msg)
        : std::runtime_error(msg) {}
	const char *SocketManager::MessageException::what() const throw()
        {return std::runtime_error::what();}
	const char *SocketManager::MemoryException::what() const throw()
        {return std::runtime_error::what();}
	const char *SocketManager::CriticalException::what() const throw()
        {return std::runtime_error::what();}

    std::ostream & SocketManager::print(std::ostream & o) const
    {
        o << "----------------------------------------------" << std::endl;
        o << "SocketManager:" << std::endl;
        o << "epollfd: " << _epollfd << std::endl;

        o << "ListeningSockets:" << std::endl;
        std::map<int, ListeningSocket*>::const_iterator it;
        for (it = _lisSockets.begin(); it != _lisSockets.end(); ++it)
            o << *(it->second) << std::endl;
        
        o << "ClientSocket:" << std::endl;
        std::map<int, ClientSocket*>::const_iterator it2;
        for (it2 = _cliSockets.begin(); it2 != _cliSockets.end(); ++it2)
            o << *(it2->second) << std::endl;
        
        o << "CGISocket:" << std::endl;
        std::map<int, CGISocket*>::const_iterator it3;
        for (it3 = _cgiSockets.begin(); it3 != _cgiSockets.end(); ++it3)
            o << *(it3->second) << std::endl;
        o << std::endl;
        o << "----------------------------------------------" << std::endl;

        return o;
    }
    std::ostream & operator<<(std::ostream & o, const SocketManager & i)
        {return i.print(o);}
}
