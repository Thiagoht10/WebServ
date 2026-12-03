# include "../../includes/ModuleInterfaces.hpp"
# include "../../includes/http/HttpParser.hpp"
# include <iostream>
# include <string>
# include <sstream>
# include <algorithm>

namespace webserv
{
    bool    HttpParser::parseHeaders() {
        HttpHeader header;

        _impl->headerEnd = _impl->data.find("\r\n\r\n");
        if (_impl->headerEnd == std::string::npos)
        {
            if (_impl->data.size() - _impl->headerStart > TOTAL_HEADERS_SIZE_LIMIT)
                return (fillParseResult(PARSE_ERROR, 431, "", false));

            _impl->parseResult.consumed = _impl->feedSize;
            return (fillParseResult(PARSE_NEED_MORE, 0, "", false));
        }
        _impl->bodyStart = _impl->headerEnd + 4;

        _impl->headerStart = _impl->requestEnd + 2;
        _impl->lineStart = _impl->headerStart;
        while (_impl->headerStart < _impl->headerEnd)
        {
            //extrai um header
            _impl->lineEnd = _impl->data.find("\r\n", _impl->lineStart);
            if (_impl->lineEnd == std::string::npos || _impl->lineEnd > _impl->headerEnd)
                return (fillParseResult(PARSE_ERROR, 400, "", false));
            _impl->lineLength = _impl->lineEnd - _impl->lineStart;
            _impl->headerLine = _impl->data.substr(_impl->lineStart, _impl->lineLength);

            _impl->headersSize += _impl->headerLine.size();
             if (_impl->headerLine.size() > HEADER_LINE_SIZE_LIMIT || _impl->headersSize > TOTAL_HEADERS_SIZE_LIMIT)
                return (fillParseResult(PARSE_ERROR, 431, "", false));

            // divide o header em name e value
            _impl->headerSeparator = _impl->headerLine.find(':');
            if (_impl->headerSeparator == std::string::npos || _impl->headerSeparator == 0)
                return (fillParseResult(PARSE_ERROR, 400, "", false));
            header.name = _impl->headerLine.substr(0, _impl->headerSeparator);

            header.value = _impl->headerLine.substr(_impl->headerSeparator + 1);
            _impl->httpRequest.headers.push_back(header);

            _impl->lineStart = _impl->lineEnd + 2;
            _impl->headerStart = _impl->lineEnd + 2;
        }
        if (_impl->headersSize > TOTAL_HEADERS_SIZE_LIMIT)
            return (fillParseResult(PARSE_ERROR, 431, "", false));

        if (!validateHeaders(_impl->httpRequest.headers))
            return false;
        return true;
    }

    bool    HttpParser::validateHeaders(HttpHeaders&    headers) {
        HttpHeaders::iterator it;
        std::size_t hostCount = 0;
        std::size_t first;
        std::size_t last;


        if (headers.size() > NUMBER_OF_HEADERS_LIMIT)
            return (fillParseResult(PARSE_ERROR, 431, "", false));
        for (it = headers.begin(); it != headers.end(); ++it)
        {
            if (it->name.empty() || isOnlyWhiteSpaces(it->name))
                return (fillParseResult(PARSE_ERROR, 400, "", false));

            // Da um trim no value de qualquer header se for preciso removendo trailing spaces e leading spaces
            if (it->name.find(' ') != std::string::npos || it->name.find('\t') != std::string::npos)
                return (fillParseResult(PARSE_ERROR, 400, "", false));

            first = it->value.find_first_not_of(" \t");
            if (first == std::string::npos)
                it->value.clear();
            else
            {
                last = it->value.find_last_not_of(" \t");
                it->value = it->value.substr(first, last - first + 1);
            }

            // verifica se o value do header "HOST" e empty
            if (isHeaderName(it->name, "HOST") && it->value.empty() 
                && _impl->httpVersion)
                return (fillParseResult(PARSE_ERROR, 400, "", false));
            if (!isValidHeaderName(it->name))
                return (fillParseResult(PARSE_ERROR, 400, "", false));
        }

        // verifica se existe um "HOST" na versao 1.1 e se existe mais de 1 header de "HOST"
        hostCount = countHeaderNameOccurrences(headers, "HOST");
        if (_impl->httpVersion && hostCount != 1)
            return (fillParseResult(PARSE_ERROR, 400, "", false));
        else if (!_impl->httpVersion && hostCount > 1)
            return (fillParseResult(PARSE_ERROR, 400, "", false));

        if (!isValidTransferEncodingHeader(headers))
            return false;

        if (!isValidContentLengthHeader(headers))
            return false;
        
        if (!countHeaderNameOccurrences(headers, "CONNECTION"))
            _impl->httpRequest.keepAlive = (_impl->httpRequest.version == "HTTP/1.1");
        else if (!isValidConnectionHeader(headers))
            return (fillParseResult(PARSE_ERROR, 400, "", false));
        return true;
    }

    bool    HttpParser::isValidConnectionHeader(const HttpHeaders&  headers) {
        HttpHeaders::const_iterator it;
        std::string tok;
        std::size_t start;
        std::size_t end;
        bool    hasClose = false;
        bool    hasKeepAlive = false;

        it = findHeader(headers, "CONNECTION");
        for (it; it != headers.end(); ++it)
        {
            if (!isHeaderName(it->name, "CONNECTION"))
                continue ;

            if (!isValidConnectionValue(it->value))
                return false;

            start = 0;
            while (start < it->value.size())
            {
                end = it->value.find(',', start);
                if (end == std::string::npos)
                    end = it->value.size();
                
                tok = trimStr(it->value.substr(start, end - start));
                if (compareTwoStringsCaseInsensitive(tok, "CLOSE"))
                    hasClose = true;
                if (compareTwoStringsCaseInsensitive(tok, "KEEP-ALIVE"))
                    hasKeepAlive = true;
                start = end + 1;
            }
        }
        if (hasClose)
            _impl->httpRequest.keepAlive = false;
        else if (hasKeepAlive)
            _impl->httpRequest.keepAlive = true;
        else
            _impl->httpRequest.keepAlive = (_impl->httpRequest.version == "HTTP/1.1");
        return true;
    }

    bool    HttpParser::isValidConnectionValue(const std::string&   value) {
        const std::string specialC = "!#$%&'*+-.^_`|~";
        std::size_t start = 0;
        std::size_t end;

        if (value.empty() || value[value.size() - 1] == ',')
            return false;

        while (start < value.size())
        {
            end = value.find(',', start);
            if (end == std::string::npos)
                end = value.size();
            
            std::string tok = trimStr(value.substr(start, end - start));
            if (tok.empty())
                return false;
            
            for (size_t i = 0; i < tok.size(); i++)
            {
                unsigned char c = tok[i];
                if (!std::isalnum(c) && specialC.find(c) == std::string::npos)
                    return false;
            }
            start = end + 1;
        }
        return true;
    }

    bool    HttpParser::isValidTransferEncodingHeader(const HttpHeaders&  headers) {
        bool    chunkedLast = false;
        bool    chunkedFound = false;
        HttpHeaders::const_iterator it;
        std::size_t start;
        std::size_t end;

        // verificar se existe um header de "Transfer-Encoding" de acordo com a versao HTTP
        if (countHeaderNameOccurrences(headers, "TRANSFER-ENCODING") != 0 
            && !_impl->httpVersion)
            return (fillParseResult(PARSE_ERROR, 400, "", false));
        // verifica se existe "Transfer-Encoding" e "Content-Length" na mesma request
        if (countHeaderNameOccurrences(headers, "TRANSFER-ENCODING") != 0 
            && countHeaderNameOccurrences(headers, "CONTENT-LENGTH") != 0)
            return (fillParseResult(PARSE_ERROR, 400, "", false));
        
        it = findHeader(headers, "TRANSFER-ENCODING");
        if (it == headers.end())
            return true;
        else
        {
            while (it != headers.end())
            {
                start = 0;
                if (!isHeaderName(it->name, "TRANSFER-ENCODING"))
                {
                    ++it;
                    continue ;
                }
                while (start < it->value.size())
                {
                    end = it->value.find(',', start);
                    if (end == std::string::npos)
                        end = it->value.size();
                    std::string token = it->value.substr(start, end - start);
                    token = trimStr(token);
                    if (token.empty())
                        return (fillParseResult(PARSE_ERROR, 400, "", false));
                    if (compareTwoStringsCaseInsensitive(token, "CHUNKED") && !chunkedFound)
                        chunkedFound = true;
                    else if (compareTwoStringsCaseInsensitive(token, "CHUNKED") && chunkedFound)
                        return (fillParseResult(PARSE_ERROR, 400, "", false));

                    if (!isSupportedTransferEncoding(token) && !chunkedFound)
                        return (fillParseResult(PARSE_ERROR, 501, "", false));
                    else if (!isSupportedTransferEncoding(token) && chunkedFound)
                        return (fillParseResult(PARSE_ERROR, 400, "", false));

                    if (compareTwoStringsCaseInsensitive(token, "CHUNKED"))
                    {
                        if (end != it->value.size())
                            return (fillParseResult(PARSE_ERROR, 400, "", false));
                        chunkedLast = true;
                    }
                    start = end + 1;
                }
                ++it;
            }
            if (!chunkedFound)
                return (fillParseResult(PARSE_ERROR, 501, "", false));
            if (!chunkedLast)
                return (fillParseResult(PARSE_ERROR, 400, "", false));
        }
        return true;
    }

    bool    HttpParser::isSupportedTransferEncoding(const std::string& token) const {
        if (compareTwoStringsCaseInsensitive(token, "GZIP")
            || compareTwoStringsCaseInsensitive(token, "COMPRESS")
            || compareTwoStringsCaseInsensitive(token, "DEFLATE")
            || compareTwoStringsCaseInsensitive(token, "BR")
            || compareTwoStringsCaseInsensitive(token, "ZSTD"))
            return false;
        else if (compareTwoStringsCaseInsensitive(token, "CHUNKED"))
            return true;
        return false;
    }

    bool    HttpParser::isValidContentLengthHeader(const HttpHeaders&    headers) {
        HttpHeaders::const_iterator header;

        if (countHeaderNameOccurrences(headers, "CONTENT-LENGTH") > 1
            && !isDuplicatesSameValue(headers, "CONTENT-LENGTH"))
            return (fillParseResult(PARSE_ERROR, 400, "", false));
        header = findHeader(headers, "CONTENT-LENGTH");
        if (header == headers.end())
            return true;
        if (header->value.empty())
            return (fillParseResult(PARSE_ERROR, 400, "", false));
        for (std::size_t i = 0; i < header->value.size(); i++)
        {
            if (!isdigit(static_cast<unsigned char>(header->value[i])))
                return (fillParseResult(PARSE_ERROR, 400, "", false));
        }
        return true;        
    }

    bool    HttpParser::isDuplicatesSameValue(const HttpHeaders& headers, const std::string& expected) {
        HttpHeaders::const_iterator it;
        std::string dup;
        bool    firstFound = false;

        for (it = headers.begin(); it != headers.end(); ++it)
        {
            if (isHeaderName(it->name, expected))
            {
                if (firstFound && dup != it->value)
                    return false;
                else if (!firstFound)
                {
                    dup = it->value;
                    firstFound = true;
                }
            }
        }
        return true;
    }

    bool    HttpParser::isValidHeaderName(const std::string& name) const {
        if (name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!#$%&'*+-.^_`|~") 
            != std::string::npos)
            return false;
        return true;
    }
}