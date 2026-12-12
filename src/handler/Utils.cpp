#include "Utils.hpp"
#include "ConfigLexer.hpp"
#include "ServerConfig.hpp"
#include <stdexcept>
#include <sstream>
#include <cctype>

namespace webserv
{
    void throwExpect(const Token& token, const std::string& msg)
    {
        std::ostringstream error;

        error << "line " << token.line << ": " << msg;
        throw std::runtime_error(error.str());
    }

    bool listenersConflict(const ListenAddress& a, const ListenAddress& b)
    {
        bool    samePort = a.port == b.port;
        bool    sameHost = a.host == b.host;

        if (samePort && (sameHost
                || a.host == "0.0.0.0" || b.host == "0.0.0.0"))
        {
            return true;
        }

        return false;
    }

    std::string convertToLower(const std::string& str)
    {
        std::string result;

        for (size_t i = 0; i < str.size(); i++)
        {
            result += static_cast<char>(std::tolower(static_cast<unsigned char>(str[i])));
        }

        return result;
    }

    std::string convertToUpper(const std::string& str)
    {
        std::string result;

        for (size_t i = 0; i < str.size(); i++)
        {
            result += static_cast<char>(std::toupper(static_cast<unsigned char>(str[i])));
        }

        return result;        
    }

    std::string trim(const std::string& value)
    {
        std::string filteredValue;
        size_t  first = value.find_first_not_of(" \t");

        if (first == value.npos)
            return filteredValue;

        size_t  last = value.find_last_not_of(" \t");
        
        filteredValue = value.substr(first, last - first + 1);
        
        return filteredValue;
    }

    bool    onlyDigit(const std::string& value)
    {
        if (value.empty())
            return false;

        for (size_t i = 0; i < value.size(); ++i)
        {
            if (!std::isdigit(static_cast<unsigned char>(value[i])))
                return false;
        }
        return true;
    }

    std::string getFileExtension(const std::string& path)
    {
        const std::string::size_type dot = path.find_last_of('.');
        const std::string::size_type slash = path.find_last_of('/');

        if (dot == std::string::npos
            || (slash != std::string::npos && dot < slash))
            return "";

        return path.substr(dot);
    }

    std::string joinPath(const std::string& directory, const std::string& name)
    {
        std::string result = directory;

        if (!directory.empty() && !name.empty() 
                && directory[directory.size() - 1] != '/' && name[0] != '/')
        {
            result += '/';
        }

        if (!directory.empty() && !name.empty()
                && directory[directory.size() - 1] == '/' && name[0] == '/')
        {
            result.erase(directory.size() - 1, 1);
        }


        result += name;

        return result;
    }
}