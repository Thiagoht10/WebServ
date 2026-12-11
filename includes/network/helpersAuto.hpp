#ifndef HELPERSAUTO_HPP
# define HELPERSAUTO_HPP

#include "ASocket.hpp"
#include <netdb.h>

namespace webserv
{
    class AutoFd
    {
    public:
        int fd;

        AutoFd(int _fd = -1);
        ~AutoFd();
        int release();
    
    private:
        AutoFd(const AutoFd &);
        AutoFd & operator=(const AutoFd &);
    };

    class AutoPid
    {
    public:
        int pid;

        AutoPid(int _pid = 0);
        ~AutoPid();
        int release();
    
    private:
        AutoPid(const AutoPid &);
        AutoPid & operator=(const AutoPid &);
    };

    class AutoSocketPtr
    {
    public:
        ASocket *ptr;

        AutoSocketPtr(ASocket *_ptr = 0);
        ~AutoSocketPtr();
        void release();
    
    private:
        AutoSocketPtr(const AutoSocketPtr &);
        AutoSocketPtr & operator=(const AutoSocketPtr &);
    };

    class AutoAiPtr
    {
    public:
        struct addrinfo *ptr;

        AutoAiPtr(struct addrinfo *_ptr = 0);
        ~AutoAiPtr();
    
    private:
        AutoAiPtr(const AutoAiPtr &);
        AutoAiPtr & operator=(const AutoAiPtr &);
    };
}

#endif
