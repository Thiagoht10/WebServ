# include "../../includes/ModuleInterfaces.hpp"
# include "../../includes/http/HttpParser.hpp"
# include <iostream>
# include <string>
# include <sstream>
# include <algorithm>
# include <cerrno>

namespace webserv
{
    bool    HttpParser::parseBody() {
        HttpHeaders::const_iterator header;

        if (countHeaderNameOccurrences(_impl->httpRequest.headers, "TRANSFER-ENCODING") == 1)
        {
            if (!parseBodyTransferEncoding())
                return false;
        }
        else if (countHeaderNameOccurrences(_impl->httpRequest.headers, "CONTENT-LENGTH"))
        {
            if (!parseBodyContentLength())
                return false;
        }
        else
            _impl->parseResult.consumed = calculateConsumed(_impl->bodyStart);
        _impl->parseStage = Impl::COMPLETE;
        return true;
    }

    bool    HttpParser::parseBodyTransferEncoding() {
        std::size_t dataEnd;
        std::size_t extensionPos = 0;
        std::string hex;

        if (!_impl->chunkedInitialized)
        {
            _impl->lineStart = _impl->bodyStart;
            _impl->chunkedInitialized = true;
        }
        while (true)
        {
            if (_impl->chunkedStage == Impl::HEX_LINE)
            {
                _impl->lineEnd = _impl->data.find("\r\n", _impl->lineStart);
                if (_impl->lineEnd == std::string::npos)
                {
                    _impl->parseResult.consumed = _impl->feedSize;
                    return (fillParseResult(PARSE_NEED_MORE, 0, "", false));
                }
                hex = _impl->data.substr(_impl->lineStart, _impl->lineEnd - _impl->lineStart);
                extensionPos = hex.find(';');
                if (extensionPos != std::string::npos)
                    hex = hex.substr(0, extensionPos);

                if (hex.empty())
                    return (fillParseResult(PARSE_ERROR, 400, "", false));

                for (std::size_t i = 0; i < hex.size(); i++)
                {
                    if (!std::isxdigit(static_cast<unsigned char>(hex[i])))
                        return (fillParseResult(PARSE_ERROR, 400, "", false));
                }

                std::stringstream ss(hex);
                ss >> std::hex >> _impl->chunkedSize;
                if (ss.fail() || !ss.eof())
                    return (fillParseResult(PARSE_ERROR, 400, "", false));

                if (_impl->chunkedSize > _maxBodyBytes - _impl->bodySizeCount)
                    return (fillParseResult(PARSE_ERROR, 413, "", false));
            
                _impl->bodySizeCount += _impl->chunkedSize;
                _impl->lineStart = _impl->lineEnd + 2;
                if (_impl->chunkedSize == 0)
                {
                    _impl->chunkedStage = Impl::TRAILER_LINE;
                    continue ;
                }
                _impl->chunkedStage = Impl::DATA_LINE;
            }

            if (_impl->bodySizeCount > _maxBodyBytes)
                return (fillParseResult(PARSE_ERROR, 413, "", false));

            if (_impl->chunkedStage == Impl::TRAILER_LINE)
            {
                _impl->lineEnd = _impl->data.find("\r\n", _impl->lineStart);
                if (_impl->lineEnd == std::string::npos)
                {
                    _impl->parseResult.consumed = _impl->feedSize;
                    return (fillParseResult(PARSE_NEED_MORE, 0, "", false));
                }

                if (_impl->lineEnd == _impl->lineStart)
                {
                    _impl->lineStart += 2;
                    _impl->chunkedInitialized = false;
                    _impl->chunkedStage = Impl::HEX_LINE;
                    _impl->parseResult.consumed = calculateConsumed(_impl->lineStart);
                    return true;
                }
                _impl->lineStart = _impl->lineEnd + 2;
            }

            if (_impl->chunkedStage == Impl::DATA_LINE)
            {
                if (_impl->data.size() - _impl->lineStart < _impl->chunkedSize + 2)
                {
                    _impl->parseResult.consumed = _impl->feedSize;
                    return (fillParseResult(PARSE_NEED_MORE, 0, "", false));
                }
                _impl->httpRequest.body.append(_impl->data, _impl->lineStart, _impl->chunkedSize);

                dataEnd = _impl->lineStart + _impl->chunkedSize;
                if (_impl->data[dataEnd] != '\r' || _impl->data[dataEnd + 1] != '\n')
                    return (fillParseResult(PARSE_ERROR, 400, "", false));

                _impl->lineStart += _impl->chunkedSize + 2;
                _impl->chunkedStage = Impl::HEX_LINE;
            }
        }
    }

    bool    HttpParser::parseBodyContentLength() {
        std::string body;
        HttpHeaders::const_iterator header;
        std::size_t contentLength;

        errno = 0;
        header = findHeader(_impl->httpRequest.headers, "CONTENT-LENGTH");
        contentLength = static_cast<std::size_t>(std::strtoul(header->value.c_str(), NULL, 10));
        if (errno == ERANGE)
            return (fillParseResult(PARSE_ERROR, 413, "", false));

        if (contentLength >_maxBodyBytes)
            return (fillParseResult(PARSE_ERROR, 413, "", false));

        body = _impl->data.substr(_impl->bodyStart);
        if (body.size() < contentLength)
        {
            _impl->parseResult.consumed = _impl->feedSize;
            return (fillParseResult(PARSE_NEED_MORE, 0, "", false));
        }
        _impl->httpRequest.body = _impl->data.substr(_impl->bodyStart, contentLength);
        _impl->parseResult.consumed = calculateConsumed(_impl->bodyStart + contentLength);
        return true;
    }
}