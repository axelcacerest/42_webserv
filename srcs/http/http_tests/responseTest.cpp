// =============================================================================
// HTTP/1.1 HttpResponse - Rigorous Test Suite
// Reference: RFC 7230 (HTTP/1.1 Message Syntax and Routing)
// =============================================================================

#include <iostream>
#include <string>
#include <fstream>
#include "../includes/HttpResponse.hpp"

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
// Helpers
// ---------------------------------------------------------------------------
static bool contains(const std::string& str, const std::string& sub) {
    return str.find(sub) != std::string::npos;
}

static bool endsWith(const std::string& str, const std::string& suffix) {
    if (str.length() >= suffix.length()) {
        return (0 == str.compare(str.length() - suffix.length(), suffix.length(), suffix));
    } else {
        return false;
    }
}

// ===========================================================================
// Tests
// ===========================================================================

static void test_basic_serialization() {
    section("1. Basic Serialization (RFC 7230)");
    HttpResponse res;
    res.setStatus(200);
    res.setBody("Hello World");
    
    std::string out = res.serialize();
    
    check("Status line starts with HTTP/1.1 200 OK\\r\\n", 
          out.find("HTTP/1.1 200 OK\r\n") == 0);
    check("Contains Content-Length: 11", contains(out, "Content-Length: 11\r\n"));
    check("Contains Server: webserv", contains(out, "Server: "));
    check("Ends with correct body", endsWith(out, "\r\nHello World"));
    
    // Verify exact separator
    check("Headers and body separated by exactly \\r\\n\\r\\n", 
          contains(out, "\r\n\r\nHello World"));
}

static void test_binary_body_safety() {
    section("2. Binary Body Safety");
    HttpResponse res;
    res.setStatus(200);
    
    // Construct a binary body with null bytes
    char binData[] = {'a', '\0', 'b', '\0', 'c'};
    std::string bodyStr(binData, 5);
    res.setBody(bodyStr);
    
    std::string out = res.serialize();
    
    check("Content-Length matches binary size exactly (5)", 
          contains(out, "Content-Length: 5\r\n"));
          
    // The total size should be headers size + 5
    size_t headerEnd = out.find("\r\n\r\n");
    check("Binary data is intact at end of serialized string", 
          out.size() == headerEnd + 4 + 5);
}

static void test_custom_headers() {
    section("3. Custom Headers Injection");
    HttpResponse res;
    res.setStatus(404);
    res.setHeader("Connection", "keep-alive");
    res.setHeader("Content-Type", "text/html");
    res.setBody("<h1>404 Not Found</h1>");
    
    std::string out = res.serialize();
    
    check("Status is 404 Not Found", out.find("HTTP/1.1 404 Not Found\r\n") == 0);
    check("Injected Connection header present", contains(out, "Connection: keep-alive\r\n"));
    check("Injected Content-Type header present", contains(out, "Content-Type: text/html\r\n"));
}

static void test_no_body_status_codes() {
    section("4. No-Body Status Codes (204 No Content)");
    HttpResponse res;
    res.setStatus(204);
    // Even if a body is set by mistake, it shouldn't ruin the fact it's 204
    // Though technically 204 shouldn't have a body at all.
    res.setBody("");
    
    std::string out = res.serialize();
    check("Content-Length is exactly 0", contains(out, "Content-Length: 0\r\n"));
    check("Ends directly after header blank line", endsWith(out, "\r\n\r\n"));
}

static void test_idempotent_serialize() {
    section("5. Idempotent Serialization");
    HttpResponse res;
    res.setStatus(500);
    res.setBody("Error");
    
    std::string out1 = res.serialize();
    std::string out2 = res.serialize();
    
    check("serialize() called twice yields identical strings", out1 == out2);
    // Note: If they change headers after calling serialize(), your class should 
    // ideally handle rebuilding or document that it's cached.
}

static void test_set_body_from_file() {
    section("6. File I/O and MIME Type Extraction");
    
    // Create a dummy file
    const char* filename = ".test_dummy.html";
    std::ofstream ofs(filename, std::ios::binary);
    ofs << "<html><body>Test</body></html>";
    ofs.close();

    HttpResponse res;
    res.setStatus(200);
    bool success = res.setBodyFromFile(filename);
    
    check("setBodyFromFile returns true on success", success);
    
    std::string out = res.serialize();
    check("MIME Type automatically set to text/html", contains(out, "Content-Type: text/html\r\n"));
    check("Body accurately read from file", endsWith(out, "\r\n\r\n<html><body>Test</body></html>"));
    check("Content-Length matches file size (30)", contains(out, "Content-Length: 30\r\n"));

    // Clean up
    std::remove(filename);
    
    // Test missing file
    HttpResponse resFail;
    bool failSuccess = resFail.setBodyFromFile("non_existent_file_12345.xyz");
    check("setBodyFromFile returns false on missing file", !failSuccess);
}

static void test_optional_headers() {
    section("7. Optional/Default Headers Injection (Date & Connection)");
    HttpResponse res;
    res.setStatus(200);
    res.setBody("Hello");
    
    std::string out = res.serialize();
    
    check("Default Connection: keep-alive header is present", contains(out, "Connection: keep-alive\r\n"));
    check("Default Date header is present", contains(out, "Date: "));
    
    // Also check that it's correctly formatted if we want
    size_t datePos = out.find("Date: ");
    if (datePos != std::string::npos) {
        check("Date ends with GMT", contains(out.substr(datePos, 40), "GMT\r\n"));
    } else {
        check("Date ends with GMT", false);
    }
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
    std::cout << " HTTP/1.1 HttpResponse Serialization - Rigorous Tests\n";
    std::cout << "=======================================================\n";
    std::cout << "\033[0m";

    test_basic_serialization();
    test_binary_body_safety();
    test_custom_headers();
    test_no_body_status_codes();
    test_idempotent_serialize();
    test_set_body_from_file();
    test_optional_headers();

    printSummary();
    return (g_fail > 0) ? 1 : 0;
}
