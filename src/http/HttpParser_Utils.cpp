# include "../../includes/ModuleInterfaces.hpp"
# include "../../includes/http/HttpParser.hpp"
# include <iostream>
# include <string>
# include <sstream>
# include <algorithm>

namespace webserv
{
    HttpHeaders::const_iterator    HttpParser::findHeader(const HttpHeaders& headers, const std::string& expected) {
        HttpHeaders::const_iterator it;
        for (it = headers.begin(); it != headers.end(); ++it)
        {
            if (isHeaderName(it->name, expected))
                return it;
        }
        return it;
    }

    bool    HttpParser::isHeaderName(std::string name, const std::string& expected) const {
        for (std::size_t i = 0; i < name.size(); i++)
            name[i] = std::toupper(static_cast<unsigned char>(name[i]));
        return (name == expected);
    }

    bool    HttpParser::compareTwoStringsCaseInsensitive(std::string str, const std::string& expected) const {
        for (std::size_t i = 0; i < str.size(); i++)
            str[i] = std::toupper(static_cast<unsigned char>(str[i]));
        return (str == expected);
    }

    std::size_t HttpParser::countHeaderNameOccurrences(const HttpHeaders& headers, const std::string& expected) {
        HttpHeaders::const_iterator it;
        std::size_t count = 0;

        for (it = headers.begin(); it != headers.end(); ++it)
        {
            if (isHeaderName(it->name, expected))
                count++;
        }
        return count;
    }

    std::string HttpParser::trimStr(const std::string& str) {
        std::size_t first = str.find_first_not_of(" \t");
        if (first == std::string::npos)
            return "";
        std::size_t last = str.find_last_not_of(" \t");

        return str.substr(first, last - first + 1);
    }

    std::size_t HttpParser::calculateConsumed(std::size_t absolutePosistion) const {
        if (absolutePosistion <= _impl->dataPrevSize)
            return 0;
        return (std::min(absolutePosistion - _impl->dataPrevSize, _impl->feedSize));
    }

    bool    HttpParser::isOnlyWhiteSpaces(const std::string& val) const {
        return val.find_first_not_of(" \t") == std::string::npos;
    }
}