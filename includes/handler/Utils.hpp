#ifndef UTIL_HPP
#define UTIL_HPP

#include <string>

namespace webserv
{
    struct Token;
    struct ListenAddress;

    void throwExpect(const Token& token, const std::string& msg);
    bool listenersConflict(const ListenAddress& a, const ListenAddress& b);
    std::string convertToLower(const std::string& str);
    std::string convertToUpper(const std::string& str);
    std::string trim(const std::string& value);
    bool    onlyDigit(const std::string& value);
    std::string getFileExtension(const std::string& path);
    std::string joinPath(const std::string& directory, const std::string& name);
}

#endif