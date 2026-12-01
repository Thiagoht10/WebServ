# include "../../includes/ModuleInterfaces.hpp"
# include "../../includes/http/HttpParser.hpp"
# include <iostream>
# include <string>
# include <sstream>

namespace webserv
{
        bool    HttpParser::parseRequestLine() {
        // extrai a request line
        _impl->requestEnd = _impl->data.find("\r\n", _impl->requestStart);
        if (_impl->requestEnd == std::string::npos)
        {
            if (_impl->data.size() - _impl->requestStart > REQUEST_LINE_SIZE_LIMIT)
                return (fillParseResult(PARSE_ERROR, 414, "", false));

            _impl->parseResult.consumed = _impl->feedSize;
            return (fillParseResult(PARSE_NEED_MORE, 0, "", false));
        }
        if (_impl->requestEnd - _impl->requestStart > REQUEST_LINE_SIZE_LIMIT)
            return (fillParseResult(PARSE_ERROR, 414, "", false));

        _impl->requestLine = _impl->data.substr(_impl->requestStart , _impl->requestEnd - _impl->requestStart);
        if (_impl->requestLine.find('\t') != std::string::npos)
            return (fillParseResult(PARSE_ERROR, 400, "", false));
    
        // comeca por encontrar o primeiro espaco para poder separar em seguida q request line em method, target e version
        _impl->lineEnd = _impl->requestLine.find(" ");
        if (_impl->lineEnd == std::string::npos || _impl->lineEnd == 0)
            return (fillParseResult(PARSE_ERROR, 400, "", false));

        _impl->lineLength = _impl->lineEnd - _impl->lineStart;
        _impl->httpRequest.method = _impl->requestLine.substr(_impl->lineStart, _impl->lineLength);

        _impl->lineStart = _impl->lineEnd + 1;
        _impl->lineEnd = _impl->requestLine.find(" ", _impl->lineStart);

        if (_impl->lineEnd == std::string::npos || _impl->lineEnd == _impl->lineStart)
            return (fillParseResult(PARSE_ERROR, 400, "", false));

        _impl->lineLength = _impl->lineEnd - _impl->lineStart;
        _impl->httpRequest.target = _impl->requestLine.substr(_impl->lineStart, _impl->lineLength);

        _impl->lineStart = _impl->lineEnd + 1;
        if (_impl->lineStart >= _impl->requestLine.size())
            return (fillParseResult(PARSE_ERROR, 400, "", false));

        _impl->httpRequest.version = _impl->requestLine.substr(_impl->lineStart);
        if (_impl->httpRequest.version.find(' ') != std::string::npos)
            return (fillParseResult(PARSE_ERROR, 400, "", false));

        if (_impl->httpRequest.method != "GET" && _impl->httpRequest.method != "POST" 
            && _impl->httpRequest.method != "DELETE")
            return (fillParseResult(PARSE_ERROR, 405, "", false));

        if (!isValidHttpVersion(_impl->httpRequest.version))
            return false;

        return true;
    }

    bool    HttpParser::isValidHttpVersion(const std::string& version) {
        if (version.length() != 8)
            return (fillParseResult(PARSE_ERROR, 400, "", false));
        if (version.compare(0, 5, "HTTP/") != 0)
            return (fillParseResult(PARSE_ERROR, 400, "", false));

        if (!isdigit(static_cast<unsigned char>(version[5]))
            || version[6] != '.'
            || !isdigit(static_cast<unsigned char>(version[7])))
            return (fillParseResult(PARSE_ERROR, 400, "", false));
            
        if (version == "HTTP/1.1")
            _impl->httpVersion = true;
        else if (version != "HTTP/1.0")
            return (fillParseResult(PARSE_ERROR, 505, "", false));

        return true;
    }
}
