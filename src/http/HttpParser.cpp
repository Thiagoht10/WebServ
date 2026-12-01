# include "../../includes/ModuleInterfaces.hpp"
# include "../../includes/http/HttpParser.hpp"
# include <iostream>
# include <string>
# include <sstream>
# include <algorithm>

namespace webserv
{
    HttpParser::HttpParser(std::size_t maxBodyBytes) : _maxBodyBytes(maxBodyBytes), 
        _impl(new Impl()) {
        _impl->parseStage = Impl::REQUEST_LINE;
        _impl->chunkedStage = Impl::HEX_LINE;

        _impl->parseResult.state = PARSE_NEED_MORE;
        _impl->parseResult.consumed = 0;
        _impl->parseResult.httpStatus = 0;
        _impl->parseResult.detail.clear();

        _impl->httpVersion = false;
        _impl->chunkedInitialized = false;
        _impl->feedSize = 0;
        _impl->dataPrevSize = 0;
        _impl->headerStart = 0;
        _impl->headerEnd = 0;
        _impl->headersSize = 0;
        _impl->bodyStart = 0;
        _impl->requestStart = 0;
        _impl->requestEnd = 0;
        _impl->lineStart = 0;
        _impl->lineEnd = 0;
        _impl->lineLength = 0;
        _impl->chunkedSize = 0;
        _impl->bodySizeCount = 0;
    }
    
    HttpParser::~HttpParser() {
        delete _impl;
    }

    ParseResult HttpParser::feed(const char* data, std::size_t size) {
        _impl->dataPrevSize = _impl->data.size();
        _impl->feedSize = size;

        _impl->parseResult.consumed = 0;
        _impl->data.append(data, size);
        if (_impl->parseStage == Impl::REQUEST_LINE)
        {
            if (!parseRequestLine())
                return _impl->parseResult;
            _impl->parseResult.consumed = calculateConsumed(_impl->requestEnd + 2);
            _impl->parseStage = Impl::HEADERS;
        }

        if (_impl->parseStage == Impl::HEADERS)
        {
            if (!parseHeaders())
                return _impl->parseResult;
            _impl->parseStage = Impl::BODY;
        }

        if (_impl->parseStage == Impl::BODY)
        {
            if (!parseBody())
                return _impl->parseResult;
        }
        _impl->parseResult.state = PARSE_COMPLETE;
        return _impl->parseResult;
    }

    bool    HttpParser::fillParseResult(ParseState state, int httpStatus, std::string details, bool tf) {
        _impl->parseResult.state = state;
        _impl->parseResult.httpStatus = httpStatus;
        _impl->parseResult.detail = details;
        return tf;
    }

    ParseResult HttpParser::endOfInput() {
        if (_impl->parseResult.state == PARSE_ERROR)
            return _impl->parseResult;

        if (_impl->parseStage == Impl::COMPLETE)
        {
            _impl->parseResult.state = PARSE_COMPLETE;
            _impl->parseResult.httpStatus = 0;
            _impl->parseResult.consumed = 0;
            _impl->parseResult.detail.clear();
            return _impl->parseResult;
        }

        _impl->parseResult.consumed = 0;
        fillParseResult(PARSE_ERROR, 400, "Unexpected end of input", false);
        return _impl->parseResult;
    }

    void    HttpParser::reset() {
        _impl->parseStage = Impl::REQUEST_LINE;
        _impl->chunkedStage = Impl::HEX_LINE;

        _impl->parseResult.state = PARSE_NEED_MORE;
        _impl->parseResult.consumed = 0;
        _impl->parseResult.httpStatus = 0;
        _impl->parseResult.detail.clear();

        _impl->data.clear();

        _impl->httpVersion = false;
        _impl->chunkedInitialized = false;

        _impl->feedSize = 0;
        _impl->dataPrevSize = 0;
        _impl->headerStart = 0;
        _impl->headerEnd = 0;
        _impl->headersSize = 0;
        _impl->bodyStart = 0;
        _impl->requestStart = 0;
        _impl->requestEnd = 0;
        _impl->lineStart = 0;
        _impl->lineEnd = 0;
        _impl->lineLength = 0;
        _impl->chunkedSize = 0;
        _impl->bodySizeCount = 0;

        _impl->httpRequest = HttpRequest();
        _impl->parseResult = ParseResult();
    }

    const HttpRequest&  HttpParser::request() const {
        return _impl->httpRequest;
    }
}
