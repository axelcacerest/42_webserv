// Reference: RFC 7230, RFC 7231, RFC 3986

#include <iostream>
#include <string>
#include <sstream>
#include <cstring>
#include "../includes/Request.hpp"

// Test infrastructure

static int g_pass  = 0;
static int g_fail  = 0;
static int g_total = 0;

static void check(const std::string &label, bool cond)
{
    ++g_total;
    if (cond)
    {
        std::cout << "  \033[32m[PASS]\033[0m " << label << "\n";
        ++g_pass;
    }
    else
    {
        std::cout << "  \033[31m[FAIL]\033[0m " << label << "\n";
        ++g_fail;
    }
}

static void section(const std::string &name)
{
    std::cout << "\n\033[1;34m=== " << name << " ===\033[0m\n";
}

static void printSummary()
{
    std::cout << "\n\033[1m--- SUMMARY ---\033[0m\n";
    std::cout << "  Total : " << g_total << "\n";
    std::cout << "  \033[32mPassed\033[0m: " << g_pass  << "\n";
    std::cout << "  \033[31mFailed\033[0m: " << g_fail  << "\n";
    if (g_fail == 0)
        std::cout << "\033[32m  All tests passed.\033[0m\n";
    else
        std::cout << "\033[31m  " << g_fail << " test(s) failed.\033[0m\n";
}

// 1. REQUEST LINE PARSING (RFC 7230 §3.1.1)

static void test_request_line_valid_methods()
{
    section("1.1 Valid Methods - GET, POST, DELETE, PUT, HEAD");
    const char *methods[] = {"GET", "POST", "DELETE", "PUT", "HEAD", NULL};
    for (int i = 0; methods[i] != NULL; ++i)
    {
        Request req;
        std::string raw = std::string(methods[i]) + " / HTTP/1.1\r\nHost: localhost\r\n\r\n";
        req.feed(raw);
        check(std::string(methods[i]) + " method parsed correctly",
              req.getMethod() == methods[i] && req.getState() == STATE_COMPLETE);
    }
}

static void test_request_line_uri_root()
{
    section("1.2 Root URI '/'");
    Request req;
    req.feed("GET / HTTP/1.1\r\nHost: example.com\r\n\r\n");
    check("URI is '/'",        req.getUri()    == "/");
    check("Path is '/'",       req.getPath()   == "/");
    check("State is COMPLETE", req.getState()  == STATE_COMPLETE);
}

static void test_request_line_version_http10_rejected()
{
    section("1.3 HTTP/1.0 Must Be Rejected");
    Request req;
    req.feed("GET / HTTP/1.0\r\nHost: localhost\r\n\r\n");
    check("State is ERROR",     req.getState()      == STATE_ERROR);
    check("Status code is 505", req.getStatusCode() == 505);
}

static void test_request_line_version_http20_rejected()
{
    section("1.4 HTTP/2.0 Must Be Rejected");
    Request req;
    req.feed("GET / HTTP/2.0\r\nHost: localhost\r\n\r\n");
    check("State is ERROR",     req.getState()      == STATE_ERROR);
    check("Status code is 505", req.getStatusCode() == 505);
}

static void test_request_line_garbage_version()
{
    section("1.5 Garbage Version String");
    Request req;
    req.feed("GET / HXXP/1.1\r\nHost: localhost\r\n\r\n");
    check("State is ERROR", req.getState() == STATE_ERROR);
}

static void test_request_line_missing_uri()
{
    section("1.6 Missing URI (double space before version)");
    Request req;
    req.feed("GET  HTTP/1.1\r\nHost: localhost\r\n\r\n");
    check("Parser does not accept empty URI as valid",
          req.getState() == STATE_ERROR || req.getUri() != "");
}

static void test_request_line_no_crlf_only_lf()
{
    section("1.7 LF-only Line Terminator Must Not Complete Request");
    Request req;
    req.feed("GET / HTTP/1.1\nHost: localhost\n\n");
    check("Request is NOT complete with bare LF",
          req.getState() != STATE_COMPLETE);
}

static void test_request_line_lowercase_method()
{
    section("1.8 Lowercase Method Is Case-Sensitive (RFC 7231)");
    Request req;
    req.feed("get / HTTP/1.1\r\nHost: localhost\r\n\r\n");
    check("Method 'get' != 'GET'", req.getMethod() != "GET");
}

static void test_request_line_extra_spaces()
{
    section("1.9 Extra SP Between Tokens Is Invalid (RFC 7230 §3.1.1)");
    Request req;
    req.feed("GET  /index.html HTTP/1.1\r\nHost: localhost\r\n\r\n");
    check("Request with double SP is ERROR or produces wrong URI",
          req.getState() == STATE_ERROR || req.getUri() != "/index.html");
}

// 2. URI PARSING AND PATH NORMALISATION (RFC 3986)

static void test_uri_query_string()
{
    section("2.1 Query String Splitting");
    Request req;
    req.feed("GET /search?q=hello&lang=en HTTP/1.1\r\nHost: h\r\n\r\n");
    check("URI is full",          req.getUri()         == "/search?q=hello&lang=en");
    check("Path is /search",      req.getPath()        == "/search");
    check("Query string correct", req.getQueryString() == "q=hello&lang=en");
}

static void test_uri_percent_encoding_space()
{
    section("2.2 Percent-Encoded Space in Path");
    Request req;
    req.feed("GET /my%20file.txt HTTP/1.1\r\nHost: h\r\n\r\n");
    check("Path decoded to /my file.txt", req.getPath()  == "/my file.txt");
    check("State is COMPLETE",            req.getState() == STATE_COMPLETE);
}

static void test_uri_percent_encoding_slash()
{
    section("2.3 Percent-Encoded Slash %2F in Path");
    Request req;
    req.feed("GET /a%2Fb HTTP/1.1\r\nHost: h\r\n\r\n");
    check("State is COMPLETE or ERROR (not silent confusion)",
          req.getState() == STATE_COMPLETE || req.getState() == STATE_ERROR);
}

static void test_uri_dot_segments_removed()
{
    section("2.4 Dot Segment Removal /a/b/../c -> /a/c");
    Request req;
    req.feed("GET /a/b/../c HTTP/1.1\r\nHost: h\r\n\r\n");
    check("Normalized path is /a/c", req.getPath()  == "/a/c");
    check("State is COMPLETE",       req.getState() == STATE_COMPLETE);
}

static void test_uri_double_dot_at_root_rejected()
{
    section("2.5 Directory Traversal /../ Must Be Rejected");
    Request req;
    req.feed("GET /../etc/passwd HTTP/1.1\r\nHost: h\r\n\r\n");
    check("State is ERROR (traversal blocked)", req.getState() == STATE_ERROR);
    check("Status code 400 or 403",
          req.getStatusCode() == 400 || req.getStatusCode() == 403);
}

static void test_uri_double_slash_normalized()
{
    section("2.6 Double Slash //foo -> /foo");
    Request req;
    req.feed("GET //foo HTTP/1.1\r\nHost: h\r\n\r\n");
    check("Path is /foo",      req.getPath()  == "/foo");
    check("State is COMPLETE", req.getState() == STATE_COMPLETE);
}

static void test_uri_trailing_slash_preserved()
{
    section("2.7 Trailing Slash /dir/ Preserved");
    Request req;
    req.feed("GET /dir/ HTTP/1.1\r\nHost: h\r\n\r\n");
    check("Path has trailing slash", req.getPath()  == "/dir/");
    check("State is COMPLETE",       req.getState() == STATE_COMPLETE);
}

static void test_uri_malformed_percent()
{
    section("2.8 Malformed Percent Encoding %ZZ");
    Request req;
    req.feed("GET /%ZZ HTTP/1.1\r\nHost: h\r\n\r\n");
    check("State is ERROR (malformed percent)", req.getState() == STATE_ERROR);
}

static void test_uri_truncated_percent()
{
    section("2.9 Truncated Percent Encoding %2 (one hex digit)");
    Request req;
    req.feed("GET /%2 HTTP/1.1\r\nHost: h\r\n\r\n");
    check("State is ERROR (truncated percent)", req.getState() == STATE_ERROR);
}

static void test_uri_null_byte_encoded()
{
    section("2.10 Null Byte %00 in URI Must Be Rejected");
    Request req;
    req.feed("GET /%00 HTTP/1.1\r\nHost: h\r\n\r\n");
    check("State is ERROR (null byte in URI)", req.getState() == STATE_ERROR);
}

static void test_uri_long_path()
{
    section("2.11 URI > 8192 bytes triggers 414 URI Too Long");
    Request req;
    std::string longUri(8200, 'a');
    req.feed("GET /" + longUri + " HTTP/1.1\r\n");
    check("State is ERROR",
          req.getState() == STATE_ERROR);
    check("Status code 414 or 431",
          req.getStatusCode() == 414 || req.getStatusCode() == 431);
}

// 3. HEADER PARSING (RFC 7230 §3.2)

static void test_headers_host_required()
{
    section("3.1 Parser Stable Without Host Header");
    Request req;
    req.feed("GET / HTTP/1.1\r\n\r\n");
    check("Parser stable without Host (no crash)", true);
}

static void test_headers_basic_parsing()
{
    section("3.2 Basic Header Parsing");
    Request req;
    req.feed("GET / HTTP/1.1\r\n"
             "Host: example.com\r\n"
             "User-Agent: webserv-test/1.0\r\n"
             "Accept: text/html\r\n"
             "\r\n");
    check("State is COMPLETE",    req.getState()              == STATE_COMPLETE);
    check("Host header correct",  req.getHeader("Host")       == "example.com");
    check("User-Agent correct",   req.getHeader("User-Agent") == "webserv-test/1.0");
    check("Accept correct",       req.getHeader("Accept")     == "text/html");
}

static void test_headers_whitespace_trimming()
{
    section("3.3 Header Value Leading Whitespace Trimmed (RFC 7230 §3.2.6)");
    Request req;
    req.feed("GET / HTTP/1.1\r\nHost:   example.com\r\n\r\n");
    check("Leading spaces stripped", req.getHeader("Host") == "example.com");
}

static void test_headers_case_sensitive_name()
{
    section("3.4 Header Names: At Least One Case Lookup Works");
    Request req;
    req.feed("GET / HTTP/1.1\r\nhost: example.com\r\n\r\n");
    bool found = !req.getHeader("host").empty() || !req.getHeader("Host").empty();
    check("At least one case lookup returns value", found);
}

static void test_headers_duplicate_content_length()
{
    section("3.5 Duplicate Content-Length Handled");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Content-Length: 5\r\n"
             "Content-Length: 10\r\n"
             "\r\n"
             "Hello");
    if (req.getState() == STATE_COMPLETE)
    {
        size_t blen = req.getBody().length();
        check("Body length matches one declared length", blen == 5 || blen == 10);
    }
    else
    {
        check("Parser entered ERROR on duplicate Content-Length",
              req.getState() == STATE_ERROR);
    }
}

static void test_headers_no_space_after_colon()
{
    section("3.6 Header With No Space After Colon");
    Request req;
    req.feed("GET / HTTP/1.1\r\nHost:example.com\r\n\r\n");
    check("State is COMPLETE",  req.getState()        == STATE_COMPLETE);
    check("Host value correct", req.getHeader("Host") == "example.com");
}

static void test_headers_very_large_header_block()
{
    section("3.7 Header Block Exceeding Limit (431)");
    Request req;
    std::string bigVal(16000, 'X');
    req.feed("GET / HTTP/1.1\r\nHost: localhost\r\nX-Junk: " + bigVal + "\r\n\r\n");
    check("State is ERROR (header too large)",   req.getState()      == STATE_ERROR);
    check("Status 431",                          req.getStatusCode() == 431);
}

static void test_headers_connection_keep_alive()
{
    section("3.8 Connection: keep-alive Stored");
    Request req;
    req.feed("GET / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Connection: keep-alive\r\n"
             "\r\n");
    check("State is COMPLETE",      req.getState()            == STATE_COMPLETE);
    check("Connection header OK",   req.getHeader("Connection") == "keep-alive");
}

// 4. BODY PARSING - Content-Length (RFC 7230 §3.3)

static void test_body_exact_content_length()
{
    section("4.1 Body Exactly Content-Length Bytes");
    Request req;
    req.feed("POST /upload HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Content-Length: 13\r\n"
             "\r\n"
             "Hello, World!");
    check("State is COMPLETE",       req.getState()         == STATE_COMPLETE);
    check("Body is 'Hello, World!'", req.getBody()          == "Hello, World!");
    check("Body length is 13",       req.getBody().length() == 13);
}

static void test_body_partial_feed()
{
    section("4.2 Body Delivered in Multiple Chunks (streaming)");
    Request req;
    req.feed("POST /data HTTP/1.1\r\n");
    req.feed("Host: localhost\r\n");
    req.feed("Content-Length: 5\r\n");
    req.feed("\r\n");
    check("In BODY state after headers", req.getState() == STATE_BODY);
    req.feed("He");
    check("In BODY after partial data",  req.getState() == STATE_BODY);
    req.feed("llo");
    check("COMPLETE after full body",    req.getState() == STATE_COMPLETE);
    check("Body is 'Hello'",             req.getBody()  == "Hello");
}

static void test_body_zero_content_length()
{
    section("4.3 Content-Length: 0 (empty body)");
    Request req;
    req.feed("POST /empty HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Content-Length: 0\r\n"
             "\r\n");
    check("State is COMPLETE", req.getState()       == STATE_COMPLETE);
    check("Body is empty",     req.getBody().empty());
}

static void test_body_content_length_mismatch_short()
{
    section("4.4 Body Shorter Than Content-Length Stays in BODY");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Content-Length: 100\r\n"
             "\r\n"
             "only20bytesofdata!!!");
    check("State is NOT COMPLETE (waiting for more)",
          req.getState() != STATE_COMPLETE);
}

static void test_body_extra_data_after_body()
{
    section("4.5 Data Beyond Content-Length Is Left in Buffer (pipelining)");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Content-Length: 5\r\n"
             "\r\n"
             "HelloGET / HTTP/1.1\r\n");
    check("State is COMPLETE",    req.getState()         == STATE_COMPLETE);
    check("Body is exactly 5",    req.getBody().length() == 5);
    check("Body is 'Hello'",      req.getBody()          == "Hello");
}

// 5. CHUNKED TRANSFER ENCODING (RFC 7230 §4.1)

static void test_chunked_basic()
{
    section("5.1 Basic Chunked Transfer");
    Request req;
    req.feed("POST /chunked HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Transfer-Encoding: chunked\r\n"
             "\r\n"
             "5\r\n"
             "Hello\r\n"
             "6\r\n"
             " World\r\n"
             "0\r\n"
             "\r\n");
    check("State is COMPLETE",        req.getState() == STATE_COMPLETE);
    check("Body assembled correctly", req.getBody()  == "Hello World");
}

static void test_chunked_single_chunk()
{
    section("5.2 Single Chunk");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Transfer-Encoding: chunked\r\n"
             "\r\n"
             "d\r\n"
             "Hello, World!\r\n"
             "0\r\n"
             "\r\n");
    check("State is COMPLETE",       req.getState() == STATE_COMPLETE);
    check("Body is 'Hello, World!'", req.getBody()  == "Hello, World!");
}

static void test_chunked_hex_uppercase()
{
    section("5.3 Chunk Size in Uppercase Hex");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Transfer-Encoding: chunked\r\n"
             "\r\n"
             "A\r\n"
             "0123456789\r\n"
             "0\r\n"
             "\r\n");
    check("State is COMPLETE",    req.getState() == STATE_COMPLETE);
    check("Body is '0123456789'", req.getBody()  == "0123456789");
}

static void test_chunked_with_extensions()
{
    section("5.4 Chunk Extensions Ignored (e.g. 5;name=value)");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Transfer-Encoding: chunked\r\n"
             "\r\n"
             "5;ext=ignored\r\n"
             "Hello\r\n"
             "0\r\n"
             "\r\n");
    check("State is COMPLETE", req.getState() == STATE_COMPLETE);
    check("Body is 'Hello'",   req.getBody()  == "Hello");
}

static void test_chunked_missing_crlf_after_data()
{
    section("5.5 Chunk Data Not Terminated With CRLF -> ERROR");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Transfer-Encoding: chunked\r\n"
             "\r\n"
             "5\r\n"
             "HelloXX\r\n"
             "0\r\n\r\n");
    check("State is ERROR (bad chunk CRLF terminator)",
          req.getState() == STATE_ERROR);
}

static void test_chunked_invalid_hex_size()
{
    section("5.6 Invalid Chunk Size (non-hex) -> ERROR 400");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Transfer-Encoding: chunked\r\n"
             "\r\n"
             "GG\r\n"
             "data\r\n"
             "0\r\n\r\n");
    check("State is ERROR",     req.getState()      == STATE_ERROR);
    check("Status code is 400", req.getStatusCode() == 400);
}

static void test_chunked_streamed_in_parts()
{
    section("5.7 Chunked Data Streamed Byte-by-Byte");
    Request req;
    const std::string full =
        "POST / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "5\r\n"
        "Hello\r\n"
        "0\r\n"
        "\r\n";
    for (size_t i = 0; i < full.size(); ++i)
        req.feed(full.substr(i, 1));
    check("State is COMPLETE after byte-by-byte feed",
          req.getState() == STATE_COMPLETE);
    check("Body is 'Hello'", req.getBody() == "Hello");
}

static void test_chunked_zero_chunk_no_body()
{
    section("5.8 Only Terminal Chunk (empty body)");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Transfer-Encoding: chunked\r\n"
             "\r\n"
             "0\r\n"
             "\r\n");
    check("State is COMPLETE", req.getState()       == STATE_COMPLETE);
    check("Body is empty",     req.getBody().empty());
}

// 6. PIPELINING & BUFFER HANDLING

static void test_pipelined_two_requests_first_complete()
{
    section("6.1 Pipelined Requests: First Request Completes");
    Request req;
    req.feed("GET /first HTTP/1.1\r\nHost: h\r\n\r\n"
             "GET /second HTTP/1.1\r\nHost: h\r\n\r\n");
    check("First request is COMPLETE", req.getState() == STATE_COMPLETE);
    check("First URI is /first",       req.getUri()   == "/first");
}

static void test_request_split_across_feeds()
{
    section("6.2 Request Line Split Across Multiple feed() Calls");
    Request req;
    req.feed("GET ");
    check("After 'GET ': not complete",  req.getState() == STATE_REQUEST_LINE);
    req.feed("/index.html ");
    check("After URI: not complete",     req.getState() == STATE_REQUEST_LINE);
    req.feed("HTTP/1.1\r\n");
    check("After version+CRLF: headers", req.getState() == STATE_HEADERS);
    req.feed("Host: localhost\r\n\r\n");
    check("COMPLETE after headers",      req.getState() == STATE_COMPLETE);
    check("Method is GET",               req.getMethod() == "GET");
    check("URI is correct",              req.getUri()    == "/index.html");
}

static void test_headers_split_across_feeds()
{
    section("6.3 Headers Split at Arbitrary Byte Boundaries");
    Request req;
    req.feed("POST /data HTTP/1.1\r\nHost: lo");
    req.feed("calhost\r\nContent-Len");
    req.feed("gth: 4\r\n\r\ntest");
    check("State is COMPLETE",    req.getState()         == STATE_COMPLETE);
    check("Body is 'test'",       req.getBody()          == "test");
    check("Host is 'localhost'",  req.getHeader("Host")  == "localhost");
}

// 7. ERROR CONDITIONS & ROBUSTNESS

static void test_empty_feed()
{
    section("7.1 Empty feed() Call");
    Request req;
    req.feed("");
    check("State stays at REQUEST_LINE",
          req.getState() == STATE_REQUEST_LINE);
}

static void test_garbage_request()
{
    section("7.2 Completely Garbage Input - Parser Stable");
    Request req;
    req.feed("XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX\r\nXXX: YYY\r\n\r\n");
    check("Parser stable on garbage", true);
}

static void test_request_line_only_method()
{
    section("7.3 Truncated Request Line (only method, no URI or version)");
    Request req;
    req.feed("GET\r\n\r\n");
    check("State is ERROR (no URI or version)",
          req.getState() == STATE_ERROR);
}

static void test_very_long_method()
{
    section("7.4 Extremely Long Method Token");
    std::string longMethod(8200, 'A');
    Request req;
    req.feed(longMethod + " / HTTP/1.1\r\nHost: h\r\n\r\n");
    check("State is ERROR (request too large)",
          req.getState() == STATE_ERROR);
}

static void test_header_without_colon()
{
    section("7.5 Header Line Without Colon (malformed)");
    Request req;
    req.feed("GET / HTTP/1.1\r\n"
             "InvalidLineWithoutColon\r\n"
             "Host: localhost\r\n"
             "\r\n");
    check("Parser stable on header without colon",
          req.getState() == STATE_COMPLETE || req.getState() == STATE_ERROR);
    if (req.getState() == STATE_COMPLETE)
        check("Host still parsed", req.getHeader("Host") == "localhost");
}

static void test_content_length_and_chunked_together()
{
    section("7.6 Both Content-Length and Transfer-Encoding: chunked (RFC 7230 §3.3.3)");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Content-Length: 999\r\n"
             "Transfer-Encoding: chunked\r\n"
             "\r\n"
             "5\r\n"
             "Hello\r\n"
             "0\r\n"
             "\r\n");
    bool okComplete = (req.getState() == STATE_COMPLETE && req.getBody() == "Hello");
    bool okError    = (req.getState() == STATE_ERROR);
    check("Transfer-Encoding takes precedence or request rejected",
          okComplete || okError);
}

static void test_request_with_multiple_headers_same_name()
{
    section("7.7 Multiple Headers With Same Name");
    Request req;
    req.feed("GET / HTTP/1.1\r\n"
             "Host: first.com\r\n"
             "Host: second.com\r\n"
             "\r\n");
    check("State is COMPLETE",    req.getState()        == STATE_COMPLETE);
    check("Host has a value",     !req.getHeader("Host").empty());
}

// 8. COPY / ASSIGNMENT / MEMORY SAFETY

static void test_copy_constructor()
{
    section("8.1 Copy Constructor Produces Independent Object");
    Request req1;
    req1.feed("GET /original HTTP/1.1\r\nHost: h\r\n\r\n");
    Request req2(req1);
    check("Copy state is COMPLETE",   req2.getState()         == STATE_COMPLETE);
    check("Copy URI matches",         req2.getUri()           == "/original");
    check("Copy method matches",      req2.getMethod()        == "GET");
    check("Copy Host header correct", req2.getHeader("Host")  == "h");
}

static void test_assignment_operator()
{
    section("8.2 Assignment Operator");
    Request req1;
    req1.feed("POST /assign HTTP/1.1\r\nHost: h\r\nContent-Length: 2\r\n\r\nOK");
    Request req2;
    req2 = req1;
    check("Assigned state is COMPLETE", req2.getState()  == STATE_COMPLETE);
    check("Assigned body is 'OK'",      req2.getBody()   == "OK");
    check("Assigned method is POST",    req2.getMethod() == "POST");
}

static void test_self_assignment()
{
    section("8.3 Self-Assignment Safety");
    Request req;
    req.feed("GET / HTTP/1.1\r\nHost: h\r\n\r\n");
    req = req;
    check("State after self-assign is COMPLETE",
          req.getState() == STATE_COMPLETE);
}

static void test_destructor_in_error_state()
{
    section("8.4 Destructor Does Not Crash in ERROR State");
    {
        Request req;
        req.feed("GARBAGE\r\n");
    }
    check("Destructor OK in error state", true);
}

static void test_many_allocations()
{
    section("8.5 1000 Request Objects Created/Destroyed");
    for (int i = 0; i < 1000; ++i)
    {
        Request req;
        req.feed("GET /index HTTP/1.1\r\nHost: localhost\r\n\r\n");
    }
    check("1000 objects created and destroyed without crash", true);
}

// 9. RFC COMPLIANCE EDGE CASES

static void test_get_with_body_content_length()
{
    section("9.1 GET With Body and Content-Length (unusual but valid)");
    Request req;
    req.feed("GET / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Content-Length: 4\r\n"
             "\r\n"
             "body");
    check("Parser stable with GET+body",
          req.getState() == STATE_COMPLETE || req.getState() == STATE_ERROR);
}

static void test_head_no_body()
{
    section("9.2 HEAD Request Has No Body");
    Request req;
    req.feed("HEAD /resource HTTP/1.1\r\nHost: localhost\r\n\r\n");
    check("State is COMPLETE", req.getState()  == STATE_COMPLETE);
    check("Method is HEAD",    req.getMethod() == "HEAD");
    check("Body is empty",     req.getBody().empty());
}

static void test_delete_no_body()
{
    section("9.3 DELETE Request Has No Body");
    Request req;
    req.feed("DELETE /resource HTTP/1.1\r\nHost: localhost\r\n\r\n");
    check("State is COMPLETE", req.getState()  == STATE_COMPLETE);
    check("Method is DELETE",  req.getMethod() == "DELETE");
}

static void test_uri_asterisk()
{
    section("9.4 OPTIONS * (server-wide request)");
    Request req;
    req.feed("OPTIONS * HTTP/1.1\r\nHost: localhost\r\n\r\n");
    check("Parser handles OPTIONS *",
          req.getState() == STATE_COMPLETE || req.getState() == STATE_ERROR);
}

static void test_very_deep_path()
{
    section("9.5 Very Deep Path /a/b/.../z (50 segments)");
    std::string deepPath = "";
    for (int i = 0; i < 50; ++i)
        deepPath += "/seg";
    Request req;
    req.feed("GET " + deepPath + " HTTP/1.1\r\nHost: h\r\n\r\n");
    check("Parser handles deep path without crash",
          req.getState() == STATE_COMPLETE || req.getState() == STATE_ERROR);
}

static void test_path_dot_only()
{
    section("9.6 Path /. Normalizes to /");
    Request req;
    req.feed("GET /. HTTP/1.1\r\nHost: h\r\n\r\n");
    check("Path is '/'",       req.getPath()  == "/");
    check("State is COMPLETE", req.getState() == STATE_COMPLETE);
}

static void test_path_multiple_dots_normalized()
{
    section("9.7 Path /a/./b/./c Normalizes to /a/b/c");
    Request req;
    req.feed("GET /a/./b/./c HTTP/1.1\r\nHost: h\r\n\r\n");
    check("Path is /a/b/c",    req.getPath()  == "/a/b/c");
    check("State is COMPLETE", req.getState() == STATE_COMPLETE);
}

static void test_chunked_multiple_chunks()
{
    section("9.8 Chunked with 4 chunks assembled correctly");
    Request req;
    req.feed("POST / HTTP/1.1\r\n"
             "Host: localhost\r\n"
             "Transfer-Encoding: chunked\r\n"
             "\r\n"
             "4\r\n"
             "Wiki\r\n"
             "5\r\n"
             "pedia\r\n"
             "E\r\n"
             " in\r\n\r\nchunks.\r\n"
             "0\r\n"
             "\r\n");
    check("State is COMPLETE",           req.getState() == STATE_COMPLETE);
    check("Body assembled correctly",
          req.getBody() == "Wikipedia in\r\n\r\nchunks.");
}

// main

int main()
{
    std::cout << "\033[1;37m";
    std::cout << "HTTP/1.1 Request Parser. Reference: RFC 7230 / RFC 7231 / RFC 3986\n";
    std::cout << "\033[0m";

    // 1. Request line
    test_request_line_valid_methods();
    test_request_line_uri_root();
    test_request_line_version_http10_rejected();
    test_request_line_version_http20_rejected();
    test_request_line_garbage_version();
    test_request_line_missing_uri();
    test_request_line_no_crlf_only_lf();
    test_request_line_lowercase_method();
    test_request_line_extra_spaces();

    // 2. URI
    test_uri_query_string();
    test_uri_percent_encoding_space();
    test_uri_percent_encoding_slash();
    test_uri_dot_segments_removed();
    test_uri_double_dot_at_root_rejected();
    test_uri_double_slash_normalized();
    test_uri_trailing_slash_preserved();
    test_uri_malformed_percent();
    test_uri_truncated_percent();
    test_uri_null_byte_encoded();
    test_uri_long_path();

    // 3. Headers
    test_headers_host_required();
    test_headers_basic_parsing();
    test_headers_whitespace_trimming();
    test_headers_case_sensitive_name();
    test_headers_duplicate_content_length();
    test_headers_no_space_after_colon();
    test_headers_very_large_header_block();
    test_headers_connection_keep_alive();

    // 4. Body (Content-Length)
    test_body_exact_content_length();
    test_body_partial_feed();
    test_body_zero_content_length();
    test_body_content_length_mismatch_short();
    test_body_extra_data_after_body();

    // 5. Chunked TE
    test_chunked_basic();
    test_chunked_single_chunk();
    test_chunked_hex_uppercase();
    test_chunked_with_extensions();
    test_chunked_missing_crlf_after_data();
    test_chunked_invalid_hex_size();
    test_chunked_streamed_in_parts();
    test_chunked_zero_chunk_no_body();

    // 6. Pipelining / streaming
    test_pipelined_two_requests_first_complete();
    test_request_split_across_feeds();
    test_headers_split_across_feeds();

    // 7. Error conditions
    test_empty_feed();
    test_garbage_request();
    test_request_line_only_method();
    test_very_long_method();
    test_header_without_colon();
    test_content_length_and_chunked_together();
    test_request_with_multiple_headers_same_name();

    // 8. Memory / copy safety
    test_copy_constructor();
    test_assignment_operator();
    test_self_assignment();
    test_destructor_in_error_state();
    test_many_allocations();

    // 9. RFC edge cases
    test_get_with_body_content_length();
    test_head_no_body();
    test_delete_no_body();
    test_uri_asterisk();
    test_very_deep_path();
    test_path_dot_only();
    test_path_multiple_dots_normalized();
    test_chunked_multiple_chunks();

    printSummary();
    return (g_fail > 0) ? 1 : 0;
}
