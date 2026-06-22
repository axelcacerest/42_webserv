// =============================================================================
// HTTP/1.1 ResponseFactory - Rigorous Test Suite
// =============================================================================

#include <iostream>
#include <string>
#include <fstream>
#include <sys/stat.h>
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

static bool contains(const std::string& str, const std::string& sub) {
    return str.find(sub) != std::string::npos;
}

// ===========================================================================
// Tests
// ===========================================================================

static void test_build_error_response() {
    section("1. buildErrorResponse()");
    HttpResponse res = ResponseFactory::buildErrorResponse(404);
    std::string out = res.serialize();

    check("Status is 404 Not Found", out.find("HTTP/1.1 404") == 0);
    check("Contains Content-Type: text/html", contains(out, "Content-Type: text/html\r\n"));
    check("Contains Connection: close", contains(out, "Connection: close\r\n"));
    check("Body contains the error code", contains(out, "404 Error"));
}

static void test_build_redirect_response() {
    section("2. buildRedirectResponse()");
    HttpResponse res = ResponseFactory::buildRedirectResponse(301, "http://example.com");
    std::string out = res.serialize();

    check("Status is 301 Moved Permanently", out.find("HTTP/1.1 301") == 0);
    check("Contains Location header", contains(out, "Location: http://example.com\r\n"));
    check("Body contains the URL", contains(out, "href=\"http://example.com\""));
}

static void test_build_file_response() {
    section("3. buildFileResponse()");
    
    // Create a dummy file
    const char* filename = ".test_factory.txt";
    std::ofstream ofs(filename);
    ofs << "File Content";
    ofs.close();

    HttpResponse resSuccess = ResponseFactory::buildFileResponse(filename);
    std::string outSuccess = resSuccess.serialize();
    check("Existing file returns 200 OK", outSuccess.find("HTTP/1.1 200 OK") == 0);
    check("Existing file body is correct", contains(outSuccess, "\r\n\r\nFile Content"));

    std::remove(filename);

    HttpResponse resFail = ResponseFactory::buildFileResponse("non_existent_file.xyz");
    std::string outFail = resFail.serialize();
    check("Missing file returns 404 Not Found", outFail.find("HTTP/1.1 404 Not Found") == 0);
}

static void test_build_directory_listing() {
    section("4. buildDirectoryListingResponse()");
    
    // Test on current directory
    HttpResponse resSuccess = ResponseFactory::buildDirectoryListingResponse(".", "/test_uri/");
    std::string outSuccess = resSuccess.serialize();
    
    check("Valid directory returns 200 OK", outSuccess.find("HTTP/1.1 200 OK") == 0);
    check("Content-Type is text/html", contains(outSuccess, "Content-Type: text/html\r\n"));
    check("Body contains HTML links (e.g. href=)", contains(outSuccess, "href=\"/test_uri/"));

    // Test on invalid directory! (WARNING: This might crash if not handled!)
    std::cout << "  \033[33m[WARN]\033[0m Attempting to list invalid directory. If tests crash here, you have a bug!\n";
    HttpResponse resFail = ResponseFactory::buildDirectoryListingResponse("/does_not_exist_12345", "/test_uri/");
    std::string outFail = resFail.serialize();
    
    check("Invalid directory returns 404 Not Found", outFail.find("HTTP/1.1 404 Not Found") == 0);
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
    std::cout << " HTTP/1.1 ResponseFactory - Rigorous Tests\n";
    std::cout << "=======================================================\n";
    std::cout << "\033[0m";

    test_build_error_response();
    test_build_redirect_response();
    test_build_file_response();
    test_build_directory_listing();

    printSummary();
    return (g_fail > 0) ? 1 : 0;
}
