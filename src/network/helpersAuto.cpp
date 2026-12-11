#include "helpersAuto.hpp"
#include <netdb.h>
#include <unistd.h>
#include <csignal>

namespace
{
}

namespace webserv
{
        AutoFd::AutoFd(int _fd) : fd(_fd) {}
        AutoFd::~AutoFd() {close(fd);}
        int AutoFd::release() {int temp = fd; fd = -1; return temp;}

        AutoPid::AutoPid(int _pid) : pid(_pid) {}
        AutoPid::~AutoPid() {if (pid > 0) kill(pid, SIGKILL);}
        int AutoPid::release() {int temp = pid; pid = 0; return temp;}

        AutoSocketPtr::AutoSocketPtr(ASocket *_ptr) : ptr(_ptr) {}
        AutoSocketPtr::~AutoSocketPtr() {delete ptr;}
        void AutoSocketPtr::release() {ptr = 0;}

        AutoAiPtr::AutoAiPtr(struct addrinfo *_ptr) : ptr(_ptr) {}
        AutoAiPtr::~AutoAiPtr() {if (ptr) freeaddrinfo(ptr);}
}
