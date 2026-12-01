# ifndef HTTPPARSER_HPP
# define HTTPPARSER_HPP

# define REQUEST_LINE_SIZE_LIMIT 8192
# define HEADER_LINE_SIZE_LIMIT 8192
# define TOTAL_HEADERS_SIZE_LIMIT 32768
# define NUMBER_OF_HEADERS_LIMIT 100

namespace webserv
{
    struct HttpParser::Impl
    {
        enum parseStage
        {
            REQUEST_LINE,
            HEADERS,
            BODY,
            COMPLETE,
        };

        enum chunkedBody
        {
            HEX_LINE,
            DATA_LINE,
            TRAILER_LINE,
        };

        parseStage  parseStage;
        chunkedBody chunkedStage;

        HttpRequest httpRequest;
        ParseResult parseResult;

        std::string data;
        std::size_t dataPrevSize;
        std::size_t feedSize;
        std::size_t chunkedSize;
        std::size_t headersSize;

        std::string requestLine;
        std::string headerLine;

        std::size_t headerStart;
        std::size_t headerEnd;
        std::size_t headerSeparator;
        std::size_t bodyStart;

        std::size_t requestStart;
        std::size_t requestEnd;

        std::size_t lineStart;
        std::size_t lineEnd;
        std::size_t lineLength;

        std::size_t bodySizeCount;

        bool    httpVersion;
        bool    chunkedInitialized;

    };
}

# endif