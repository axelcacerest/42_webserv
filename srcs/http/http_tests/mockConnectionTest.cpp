#include <iostream>
#include <string>
#include <vector>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstdio>
#include "../includes/Request.hpp"
#include "../includes/HttpResponse.hpp"
#include "../includes/ResponseFactory.hpp"

// ---------------------------------------------------------------------------
// Test infrastructure
// ---------------------------------------------------------------------------

static int g_pass  = 0;
static int g_fail  = 0;
static int g_total = 0;

static void check(const std::string &label, bool cond) {
    ++g_total;
    if (cond) {
        std::cout << "  \033[32m[PASS]\033[0m " << label << "\n";
        ++g_pass;
    } else {
        std::cout << "  \033[31m[FAIL]\033[0m " << label << "\n";
        ++g_fail;
    }
}

static void section(const std::string &name) {
    std::cout << "\n\033[1;34m=== " << name << " ===\033[0m\n";
}

// ---------------------------------------------------------------------------
// MOCK CONNECTION CLASS (The Blueprint for Person A)
// ---------------------------------------------------------------------------

enum ConnectionState {
    CONN_READING,
    CONN_PROCESSING,
    CONN_WRITING,
    CONN_CLOSED
};

class MockConnection {
public:
    int _fd;
    int _state;
    Request _parser;
    HttpResponse _response;
    std::string _write_buffer;
    size_t _write_offset;

    MockConnection(int fd) : _fd(fd), _state(CONN_READING), _write_offset(0) {
        // Set non-blocking just like the real epoll loop will
        fcntl(_fd, F_SETFL, O_NONBLOCK);
    }

    void handleRead() {
        char buf[4096];
        int bytes = recv(_fd, buf, sizeof(buf), 0);
        if (bytes > 0) {
            _parser.feed(std::string(buf, bytes));
            if (_parser.getState() == STATE_COMPLETE) {
                _state = CONN_PROCESSING;
                processRequest();
            } else if (_parser.getState() == STATE_ERROR) {
                _response = ResponseFactory::buildErrorResponse(400);
                queueResponse();
            }
        } else if (bytes == 0) {
            _state = CONN_CLOSED; // Client disconnected
        }
    }

    void processRequest() {
        // Mock Router: just give a 200 OK file response to whatever was asked!
        _response = ResponseFactory::buildFileResponse(".test_connection.txt");
        queueResponse();
    }

    void queueResponse() {
        _write_buffer = _response.serialize();
        _write_offset = 0;
        _state = CONN_WRITING;
    }

    void handleWrite() {
        if (_write_offset < _write_buffer.size()) {
            int bytes = send(_fd, _write_buffer.c_str() + _write_offset, _write_buffer.size() - _write_offset, 0);
            if (bytes > 0) {
                _write_offset += bytes;
            }
        }
        
        if (_write_offset == _write_buffer.size()) {
            // Keep-Alive Reset!
            _parser = Request(); // Create a fresh parser
            _write_buffer.clear();
            _write_offset = 0;
            _state = CONN_READING;
        }
    }
};

// ---------------------------------------------------------------------------
// TESTS
// ---------------------------------------------------------------------------

static void test_mock_connection_lifecycle() {
    section("1. MockConnection Lifecycle (socketpair simulation)");

    // Create a dummy file for our MockRouter to find
    std::string testFile = ".test_connection.txt";
    FILE* f = fopen(testFile.c_str(), "w");
    fprintf(f, "Simulated File Content!");
    fclose(f);

    // Create a bidirectional socket pair! 
    // sv[0] is our test suite (the client).
    // sv[1] is the MockConnection (the server).
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == -1) {
        check("socketpair creation failed", false);
        return;
    }

    // Set client socket to non-blocking too
    fcntl(sv[0], F_SETFL, O_NONBLOCK);

    MockConnection conn(sv[1]);

    // 1. Client sends a request
    std::string reqStr = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
    send(sv[0], reqStr.c_str(), reqStr.length(), 0);

    // 2. Server handles read
    conn.handleRead();
    check("Server parsed request and transitioned to WRITING", conn._state == CONN_WRITING);

    // 3. Server handles write
    conn.handleWrite();
    check("Server sent response and reset to READING (Keep-Alive)", conn._state == CONN_READING);

    // 4. Client reads the response
    char buf[1024] = {0};
    recv(sv[0], buf, sizeof(buf) - 1, 0);
    std::string resStr(buf);
    
    check("Response starts with HTTP/1.1 200 OK", resStr.find("HTTP/1.1 200 OK") == 0);
    check("Response contains the file body", resStr.find("Simulated File Content!") != std::string::npos);

    close(sv[0]);
    close(sv[1]);
    remove(testFile.c_str());
}

static void printSummary() {
    std::cout << "\n\033[1m--- SUMMARY ---\033[0m\n";
    std::cout << "  Total : " << g_total << "\n";
    std::cout << "  \033[32mPassed\033[0m: " << g_pass  << "\n";
    std::cout << "  \033[31mFailed\033[0m: " << g_fail  << "\n";
    if (g_fail == 0)
        std::cout << "\033[32m  All tests passed.\033[0m\n";
    else
        std::cout << "\033[31m  " << g_fail << " test(s) failed.\033[0m\n";
}

int main() {
    std::cout << "\033[1;37m";
    std::cout << "=======================================================\n";
    std::cout << " HTTP Module: Connection Manager Integration Mock\n";
    std::cout << "=======================================================\n";
    std::cout << "\033[0m";

    test_mock_connection_lifecycle();

    printSummary();
    return (g_fail > 0) ? 1 : 0;
}
