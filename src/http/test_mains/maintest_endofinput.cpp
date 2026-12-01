
#include "../../../includes/ModuleInterfaces.hpp"
#include <iostream>

using namespace webserv;

void printResult(const std::string& testName, ParseResult result,
    ParseState expectedState, int expectedStatus)
{
    std::cout << "\n========================================\n";
    std::cout << "TEST: " << testName << "\n";
    std::cout << "========================================\n";

    std::cout << "State: ";

    if (result.state == PARSE_NEED_MORE)
        std::cout << "NEED_MORE";
    else if (result.state == PARSE_COMPLETE)
        std::cout << "COMPLETE";
    else
        std::cout << "ERROR";

    std::cout << "\nHTTP Status: " << result.httpStatus << "\n";
    std::cout << "Consumed: " << result.consumed << "\n";
    std::cout << "Detail: " << result.detail << "\n";

    if (result.state == expectedState
        && result.httpStatus == expectedStatus)
        std::cout << "RESULT: PASS\n";
    else
        std::cout << "RESULT: FAIL\n";
}

int main()
{
    ParseResult result;

    // TEST 1: EOF before receiving anything
    {
        HttpParser parser(1024);

        result = parser.endOfInput();

        printResult("EOF without receiving data", result,
            PARSE_ERROR, 400);
    }

    // TEST 2: EOF during request line
    {
        HttpParser parser(1024);

        const char* request = "GET / HTTP/1.1";
        parser.feed(request, 14);

        result = parser.endOfInput();

        printResult("EOF during request line", result,
            PARSE_ERROR, 400);
    }

    // TEST 3: EOF during headers
    {
        HttpParser parser(1024);

        const char* request =
            "GET / HTTP/1.1\r\n"
            "Host: localhost\r\n";

        parser.feed(request, 34);

        result = parser.endOfInput();

        printResult("EOF during headers", result,
            PARSE_ERROR, 400);
    }

    // TEST 4: EOF during Content-Length body
    {
        HttpParser parser(1024);

        const char* request =
            "POST / HTTP/1.1\r\n"
            "Host: localhost\r\n"
            "Content-Length: 10\r\n"
            "\r\n"
            "hello";

        parser.feed(request, 57);

        result = parser.endOfInput();

        printResult("EOF during Content-Length body", result,
            PARSE_ERROR, 400);
    }

    // TEST 5: EOF during chunked body
    {
        HttpParser parser(1024);

        const char* request =
            "POST / HTTP/1.1\r\n"
            "Host: localhost\r\n"
            "Transfer-Encoding: chunked\r\n"
            "\r\n"
            "5\r\n"
            "hello\r\n";

        std::size_t size = 0;
        while (request[size] != '\0')
            size++;

        parser.feed(request, size);

        result = parser.endOfInput();

        printResult("EOF during chunked body", result,
            PARSE_ERROR, 400);
    }

    // TEST 6: EOF after a complete request
    {
        HttpParser parser(1024);

        const char* request =
            "GET / HTTP/1.1\r\n"
            "Host: localhost\r\n"
            "\r\n";

        std::size_t size = 0;
        while (request[size] != '\0')
            size++;

        parser.feed(request, size);

        result = parser.endOfInput();

        printResult("EOF after complete request", result,
            PARSE_COMPLETE, 0);
    }

    return 0;
}
