#include <iostream>
#include <string>
#include "../includes/Request.hpp"

// Simple helper to print [PASS] or [FAIL]
void check(const std::string& testName, bool condition) {
    std::cout << testName << ": ";
    if (condition) std::cout << "\033[32m[PASS]\033[0m\n";
    else std::cout << "\033[31m[FAIL]\033[0m\n";
}

void testSimpleGet() {
    std::cout << "\n--- testSimpleGet ---\n";
    Request req;
    
    req.feed("GET /index.html HTTP/1.1\r\n");
    req.feed("Host: localhost\r\n");
    req.feed("User-Agent: curl/7.68.0\r\n");
    req.feed("\r\n");
    
    check("State is COMPLETE", req.getState() == STATE_COMPLETE);
    check("Method is GET", req.getMethod() == "GET");
    check("URI is /index.html", req.getUri() == "/index.html");
    check("Host header is localhost", req.getHeader("Host") == "localhost");
}

void testPostWithBody() {
    std::cout << "\n--- testPostWithBody ---\n";
    Request req;
    
    req.feed("POST /submit HTTP/1.1\r\n");
    req.feed("Content-Length: 11\r\n");
    req.feed("\r\n");
    req.feed("Hello World");
    
    check("State is COMPLETE", req.getState() == STATE_COMPLETE);
    check("Method is POST", req.getMethod() == "POST");
    check("Body is correct", req.getBody() == "Hello World");
}

void testPipelinedRequests() {
    std::cout << "\n--- testPipelinedRequests ---\n";
    Request req;
    
    // Simulate reading 1.5 requests in one recv()
    req.feed("GET /first HTTP/1.1\r\n\r\nGET /secon");
    
    check("First request complete", req.getState() == STATE_COMPLETE);
    check("First URI is /first", req.getUri() == "/first");
    
    // Note: To truly test keep-alive, you will eventually need a `req.reset()` 
    // method that preserves the leftover buffer! (Task 3.6)
}

int main() {
    std::cout << "Starting Request Parser Tests...\n";
    
    testSimpleGet();
    testPostWithBody();
    testPipelinedRequests();
    
    return 0;
}
