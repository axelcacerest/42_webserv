#include <cctype>
#include <cstdlib>
#include "../includes/http.hpp"

void testDecode(const std::string& input, const std::string& expected) {
    std::string result = decodePercent(input);
    std::cout << "Decode: " << input << " -> " << result;
    if (result == expected) std::cout << " [PASS]\n";
    else std::cout << " [FAIL] (Expected: " << expected << ")\n";
}

int main() {
    std::cout << "--- Testing decodePercent ---\n";
    testDecode("/my%20file.txt", "/my file.txt");
    testDecode("/special%3A%2F%3F%23", "/special:/?#");
    testDecode("%", "");           // Malformed: too short
    testDecode("%2", "");          // Malformed: too short
    testDecode("%2Z", "");         // Malformed: non-hex
	testDecode("%4B", "K");
    
    
    std::cout << "\n--- Testing normalizePath ---\n";
    std::cout << normalizePath("/a/b/../c") << " (Expected: /a/c)\n";
    std::cout << normalizePath("/a/../../c") << " (Expected: \"\" - out of bounds)\n";
    std::cout << normalizePath("/a//b/./c") << " (Expected: /a/b/c)\n";
    
    return 0;
}