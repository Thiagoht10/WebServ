
#include "../../../includes/ModuleInterfaces.hpp"
#include "../../../includes/http/HttpParser.hpp"

#include <iostream>
#include <string>

using namespace webserv;

static int g_passed = 0;
static int g_failed = 0;

static void printResult(const std::string& name, bool passed)
{
    if (passed)
    {
        std::cout << "[PASS] " << name << std::endl;
        ++g_passed;
    }
    else
    {
        std::cout << "[FAIL] " << name << std::endl;
        ++g_failed;
    }
}

static std::string makeRequest(
    const std::string& version,
    const std::string& connection)
{
    std::string request;

    request = "GET / HTTP/" + version + "\r\n";
    request += "Host: example.com\r\n";

    if (!connection.empty())
        request += connection;

    request += "\r\n";
    return request;
}

static void testKeepAlive(
    const std::string& name,
    const std::string& version,
    const std::string& connection,
    bool expected)
{
    HttpParser parser(1000000);
    std::string request = makeRequest(version, connection);

    ParseResult result = parser.feed(request.c_str(), request.size());

    bool passed = (result.state == PARSE_COMPLETE
        && parser.request().keepAlive == expected);

    printResult(name, passed);

    if (!passed)
    {
        std::cout << "    Expected keepAlive: " << expected << std::endl;
        std::cout << "    Actual keepAlive: "
                  << parser.request().keepAlive << std::endl;
    }
}

static void testInvalidConnection(
    const std::string& name,
    const std::string& connection)
{
    HttpParser parser(10000000);
    std::string request = makeRequest("1.1", connection);

    ParseResult result = parser.feed(request.c_str(), request.size());

    bool passed = (result.state == PARSE_ERROR
        && result.httpStatus == 400);

    printResult(name, passed);

    if (!passed)
    {
        std::cout << "    Expected HTTP status: 400" << std::endl;
        std::cout << "    Actual HTTP status: "
                  << result.httpStatus << std::endl;
    }
}

static void runTests()
{
    std::cout << "\n===== HTTP/1.0 DEFAULTS =====\n";

    testKeepAlive(
        "HTTP/1.0 - No Connection header",
        "1.0", "", false);

    testKeepAlive(
        "HTTP/1.0 - keep-alive",
        "1.0", "Connection: keep-alive\r\n", true);

    testKeepAlive(
        "HTTP/1.0 - close",
        "1.0", "Connection: close\r\n", false);

    testKeepAlive(
        "HTTP/1.0 - Unknown option",
        "1.0", "Connection: custom-option\r\n", false);

    std::cout << "\n===== HTTP/1.1 DEFAULTS =====\n";

    testKeepAlive(
        "HTTP/1.1 - No Connection header",
        "1.1", "", true);

    testKeepAlive(
        "HTTP/1.1 - keep-alive",
        "1.1", "Connection: keep-alive\r\n", true);

    testKeepAlive(
        "HTTP/1.1 - close",
        "1.1", "Connection: close\r\n", false);

    testKeepAlive(
        "HTTP/1.1 - Unknown option",
        "1.1", "Connection: custom-option\r\n", true);

    testKeepAlive(
        "HTTP/1.1 - Unknown option + keep-alive",
        "1.1", "Connection: custom-option, keep-alive\r\n", true);

    std::cout << "\n===== CASE INSENSITIVITY =====\n";

    testKeepAlive(
        "Lowercase close",
        "1.1", "Connection: close\r\n", false);

    testKeepAlive(
        "Uppercase CLOSE",
        "1.1", "Connection: CLOSE\r\n", false);

    testKeepAlive(
        "Mixed case Keep-Alive",
        "1.1", "Connection: KeEp-AlIvE\r\n", true);

    std::cout << "\n===== MULTIPLE TOKENS =====\n";

    testKeepAlive(
        "keep-alive, close",
        "1.1", "Connection: keep-alive, close\r\n", false);

    testKeepAlive(
        "close, keep-alive",
        "1.1", "Connection: close, keep-alive\r\n", false);

    testKeepAlive(
        "Duplicate keep-alive",
        "1.1", "Connection: keep-alive, keep-alive\r\n", true);

    testKeepAlive(
        "Duplicate close",
        "1.1", "Connection: close, close\r\n", false);

    std::cout << "\n===== MULTIPLE CONNECTION HEADERS =====\n";

    testKeepAlive(
        "Two headers: keep-alive then close",
        "1.1",
        "Connection: keep-alive\r\nConnection: close\r\n",
        false);

    testKeepAlive(
        "Two headers: close then keep-alive",
        "1.1",
        "Connection: close\r\nConnection: keep-alive\r\n",
        false);

    testKeepAlive(
        "Two headers: keep-alive and keep-alive",
        "1.1",
        "Connection: keep-alive\r\nConnection: keep-alive\r\n",
        true);

    testKeepAlive(
        "Two headers: unknown options",
        "1.1",
        "Connection: custom-one\r\nConnection: custom-two\r\n",
        true);

    std::cout << "\n===== INVALID CONNECTION VALUES =====\n";

    testInvalidConnection(
        "Empty Connection value",
        "Connection: \r\n");

    testInvalidConnection(
        "Consecutive commas",
        "Connection: keep-alive,,close\r\n");

    testInvalidConnection(
        "Trailing comma",
        "Connection: keep-alive,\r\n");

    testInvalidConnection(
        "Leading comma",
        "Connection: ,close\r\n");

    testInvalidConnection(
        "Whitespace inside token",
        "Connection: keep alive\r\n");

    std::cout << "\n================================\n";
    std::cout << "Passed: " << g_passed << std::endl;
    std::cout << "Failed: " << g_failed << std::endl;
    std::cout << "Total:  " << g_passed + g_failed << std::endl;
    std::cout << "================================\n";
}

int main()
{
    runTests();
    return (g_failed != 0);
}
