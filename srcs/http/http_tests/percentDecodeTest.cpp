// =============================================================================
// HTTP/1.1 Utility Functions - Rigorous Test Suite
// Tests: decodePercent() and normalizePath()
// Reference: RFC 3986 (URI), RFC 7230 (HTTP/1.1)
// =============================================================================

#include <iostream>
#include <string>
#include "../includes/http.hpp"

// ---------------------------------------------------------------------------
// Test infrastructure
// ---------------------------------------------------------------------------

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

static void decodeCheck(const std::string &input,
                        const std::string &expected,
                        const std::string &label)
{
    std::string result = decodePercent(input);
    check(label + " | input='" + input + "' expect='" + expected + "' got='" + result + "'",
          result == expected);
}

static void normalizeCheck(const std::string &input,
                           const std::string &expected,
                           const std::string &label)
{
    std::string result = normalizePath(input);
    check(label + " | input='" + input + "' expect='" + expected + "' got='" + result + "'",
          result == expected);
}

// ===========================================================================
// decodePercent() tests
// ===========================================================================

static void test_decode_no_encoding()
{
    section("D.1 No Encoding - Pass-through");
    decodeCheck("/index.html",  "/index.html",  "plain ASCII path");
    decodeCheck("/",            "/",            "root");
    decodeCheck("",             "",             "empty string");
    decodeCheck("hello",        "hello",        "no slashes");
}

static void test_decode_space()
{
    section("D.2 Space Encoding %20");
    decodeCheck("/my%20file.txt",    "/my file.txt",    "%20 -> space");
    decodeCheck("/a%20b%20c",        "/a b c",          "multiple %20");
    decodeCheck("%20%20%20",         "   ",             "three spaces");
}

static void test_decode_special_chars()
{
    section("D.3 Special RFC 3986 Characters");
    decodeCheck("%3A",   ":",   "%3A -> colon");
    decodeCheck("%2F",   "/",   "%2F -> slash");
    decodeCheck("%3F",   "?",   "%3F -> question mark");
    decodeCheck("%23",   "#",   "%23 -> hash");
    decodeCheck("%40",   "@",   "%40 -> at sign");
    decodeCheck("%5B",   "[",   "%5B -> open bracket");
    decodeCheck("%5D",   "]",   "%5D -> close bracket");
}

static void test_decode_uppercase_hex()
{
    section("D.4 Uppercase Hex Digits");
    decodeCheck("%4B",  "K",  "%4B -> K");
    decodeCheck("%41",  "A",  "%41 -> A");
    decodeCheck("%5A",  "Z",  "%5A -> Z");
    decodeCheck("%46",  "F",  "%46 -> F");
}

static void test_decode_lowercase_hex()
{
    section("D.5 Lowercase Hex Digits");
    decodeCheck("%4b",  "K",  "%4b -> K (lowercase)");
    decodeCheck("%61",  "a",  "%61 -> a");
    decodeCheck("%7a",  "z",  "%7a -> z");
    decodeCheck("%6f",  "o",  "%6f -> o");
}

static void test_decode_mixed_case_hex()
{
    section("D.6 Mixed Case Hex Digits");
    decodeCheck("%4B",  "K",  "%4B uppercase");
    decodeCheck("%4b",  "K",  "%4b lowercase");
    decodeCheck("%aB",  "\xab", "%aB mixed");
}

static void test_decode_malformed_truncated()
{
    section("D.7 Malformed: Truncated Percent Sequences");
    decodeCheck("%",    "",   "lone % at end");
    decodeCheck("%2",   "",   "% with one hex digit");
    decodeCheck("a%",   "",   "char then lone %");
    decodeCheck("a%2",  "",   "char then truncated");
}

static void test_decode_malformed_non_hex()
{
    section("D.8 Malformed: Non-Hex Characters After %");
    decodeCheck("%ZZ",   "",   "%ZZ both non-hex");
    decodeCheck("%GG",   "",   "%GG both non-hex");
    decodeCheck("%2Z",   "",   "%2Z second non-hex");
    decodeCheck("%Z2",   "",   "%Z2 first non-hex");
    decodeCheck("%0G",   "",   "%0G second non-hex");
}

static void test_decode_null_byte()
{
    section("D.9 Null Byte %00 Must Be Rejected");
    decodeCheck("%00",       "",   "%00 -> rejected");
    decodeCheck("/path%00",  "",   "path with embedded null");
    decodeCheck("%00abc",    "",   "null at start");
}

static void test_decode_multiple_sequences()
{
    section("D.10 Multiple Percent Sequences");
    decodeCheck("/special%3A%2F%3F%23", "/special:/?#", "mixed special chars");
    decodeCheck("%41%42%43",            "ABC",          "three letters encoded");
    decodeCheck("%2F%2F",               "//",           "two slashes encoded");
}

static void test_decode_non_ascii()
{
    section("D.11 Non-ASCII Encoded Bytes (UTF-8 sequences)");
    // These are valid percent-encoded bytes; decoding is byte-level
    decodeCheck("%C3%A9",  "\xC3\xA9",  "UTF-8 e-acute (two bytes)");
    decodeCheck("%E2%82%AC", "\xE2\x82\xAC", "UTF-8 euro sign (three bytes)");
}

// ===========================================================================
// normalizePath() tests
// ===========================================================================

static void test_normalize_basic()
{
    section("N.1 Basic Paths");
    normalizeCheck("/",           "/",       "root stays root");
    normalizeCheck("/index.html", "/index.html", "simple file");
    normalizeCheck("/a/b/c",      "/a/b/c",  "multi-segment");
}

static void test_normalize_dot_segments()
{
    section("N.2 Dot Segment Removal (RFC 3986 §5.2.4)");
    normalizeCheck("/a/b/../c",       "/a/c",    "/a/b/../c -> /a/c");
    normalizeCheck("/a/./b",          "/a/b",    "/a/./b -> /a/b");
    normalizeCheck("/a/b/./c/./d",    "/a/b/c/d","multiple dots");
    normalizeCheck("/.",              "/",       "/. -> /");
    normalizeCheck("/a/.",            "/a",      "/a/. -> /a");
}

static void test_normalize_multiple_dot_segments()
{
    section("N.3 Multiple Consecutive .. Segments");
    normalizeCheck("/a/b/c/../../d",  "/a/d",    "two dotdots");
    normalizeCheck("/a/b/c/../../../d", "/d",    "three dotdots");
}

static void test_normalize_traversal_rejected()
{
    section("N.4 Directory Traversal Must Return Empty String");
    normalizeCheck("/../etc/passwd",  "",   "/../ at root");
    normalizeCheck("/../..",          "",   "/../../ at root");
    normalizeCheck("/a/../../..",     "",   "three levels up from one");
}

static void test_normalize_double_slash()
{
    section("N.5 Double Slash Collapsed");
    normalizeCheck("//foo",      "/foo",    "//foo -> /foo");
    normalizeCheck("/a//b",      "/a/b",    "/a//b -> /a/b");
    normalizeCheck("///",        "/",       "/// -> /");
    normalizeCheck("//a//b//c",  "/a/b/c",  "many double slashes");
}

static void test_normalize_trailing_slash()
{
    section("N.6 Trailing Slash Preserved");
    normalizeCheck("/dir/",       "/dir/",    "trailing slash kept");
    normalizeCheck("/a/b/c/",     "/a/b/c/",  "deep dir trailing slash");
}

static void test_normalize_no_trailing_slash()
{
    section("N.7 No Trailing Slash on Files");
    normalizeCheck("/file.txt",   "/file.txt", "no trailing slash added");
    normalizeCheck("/a/b",        "/a/b",      "deep file no trailing slash");
}

static void test_normalize_combined()
{
    section("N.8 Combined Dot + Double Slash");
    normalizeCheck("/a//b/../c",   "/a/c",   "//  and .. combined");
    normalizeCheck("/a/./b//c",    "/a/b/c", ". and // combined");
}

static void test_normalize_empty_result_is_slash()
{
    section("N.9 Empty Stack After Normalization Becomes /");
    normalizeCheck("/a/..",  "/",  "/a/.. -> /");
    normalizeCheck("/a/b/../..", "/", "/a/b/../.. -> /");
}

// ===========================================================================
// main
// ===========================================================================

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

int main()
{
    std::cout << "\033[1;37m";
    std::cout << "=======================================================\n";
    std::cout << " HTTP/1.1 Utility Functions - Rigorous Test Suite\n";
    std::cout << " decodePercent() + normalizePath()\n";
    std::cout << " Reference: RFC 3986\n";
    std::cout << "=======================================================\n";
    std::cout << "\033[0m";

    // decodePercent tests
    test_decode_no_encoding();
    test_decode_space();
    test_decode_special_chars();
    test_decode_uppercase_hex();
    test_decode_lowercase_hex();
    test_decode_mixed_case_hex();
    test_decode_malformed_truncated();
    test_decode_malformed_non_hex();
    test_decode_null_byte();
    test_decode_multiple_sequences();
    test_decode_non_ascii();

    // normalizePath tests
    test_normalize_basic();
    test_normalize_dot_segments();
    test_normalize_multiple_dot_segments();
    test_normalize_traversal_rejected();
    test_normalize_double_slash();
    test_normalize_trailing_slash();
    test_normalize_no_trailing_slash();
    test_normalize_combined();
    test_normalize_empty_result_is_slash();

    printSummary();
    return (g_fail > 0) ? 1 : 0;
}
