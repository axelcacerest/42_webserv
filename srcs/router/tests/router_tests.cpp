#include "../../http/includes/Request.hpp"
#include "../includes/Router.hpp"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <sys/stat.h>
#include <unistd.h>

// Setup filesystem for tests
void setupFS() {
  system("mkdir -p /tmp/www/uploads");
  system("mkdir -p /tmp/www/cgi-bin");
  system("touch /tmp/www/index.html");
  system("touch /tmp/www/file.txt"); // /uploads/file.txt resolves to
                                     // /tmp/www/file.txt
  system("touch /tmp/www/hello.py"); // /cgi-bin/hello.py resolves to
                                     // /tmp/www/hello.py
}

void printResult(const std::string &testName, const HandlerResult &res) {
  std::cout << "--- " << testName << " ---" << std::endl;
  std::cout << "Type: ";
  switch (res.type) {
  case HandlerResult::STATIC_FILE:
    std::cout << "STATIC_FILE";
    break;
  case HandlerResult::DIRECTORY_LISTING:
    std::cout << "DIRECTORY_LISTING";
    break;
  case HandlerResult::CGI_EXECUTE:
    std::cout << "CGI_EXECUTE";
    break;
  case HandlerResult::REDIRECT:
    std::cout << "REDIRECT";
    break;
  case HandlerResult::ERROR_PAGE:
    std::cout << "ERROR_PAGE";
    break;
  }
  std::cout << "\nPath: " << res.filesystem_path << "\nRedirect: ["
            << res.redirect_code << "] " << res.redirect_url
            << "\nError: " << res.error_code << "\n"
            << std::endl;
}

// Helper to construct a parsed Request
Request buildReq(const std::string &raw) {
  Request req;
  req.feed(raw);
  return req;
}

int main() {
  setupFS();

  Server server;
  server._root = "/tmp/www";
  server._client_max_body_size = 1048576; // 1MB

  Location rootLoc;
  rootLoc._path = "/";
  rootLoc._methods.insert("GET");
  rootLoc._index = "index.html";
  rootLoc._autoindex = false;

  Location uploadsLoc;
  uploadsLoc._path = "/uploads";
  uploadsLoc._methods.insert("GET");
  uploadsLoc._methods.insert("POST");
  uploadsLoc._methods.insert("DELETE");
  uploadsLoc._upload_dir = "/tmp/www/uploads";
  uploadsLoc._autoindex = true;

  Location redirectLoc;
  redirectLoc._path = "/redirect";
  redirectLoc._methods.insert("GET");
  redirectLoc._redirect_code = 301;
  redirectLoc._redirect_url = "/";

  Location cgiLoc;
  cgiLoc._path = "/cgi-bin";
  cgiLoc._methods.insert("GET");
  cgiLoc._methods.insert("POST");
  cgiLoc._cgi_ext = ".py";
  cgiLoc._cgi_path = "/usr/bin/python3";

  server._locations.push_back(uploadsLoc);
  server._locations.push_back(redirectLoc);
  server._locations.push_back(cgiLoc);
  server._locations.push_back(rootLoc);

  Router router;

  // 1. Exact Match /
  printResult(
      "GET / (Root Index)",
      router.route(buildReq("GET / HTTP/1.1\r\nHost: loc\r\n\r\n"), server));

  // 2. Prefix Match
  printResult(
      "GET /uploads/file.txt",
      router.route(
          buildReq("GET /uploads/file.txt HTTP/1.1\r\nHost: loc\r\n\r\n"),
          server));

  // 3. Fallback to /
  printResult(
      "GET /nonexistent",
      router.route(buildReq("GET /nonexistent HTTP/1.1\r\nHost: loc\r\n\r\n"),
                   server));

  // 4. Method not allowed
  printResult(
      "DELETE / (Not allowed)",
      router.route(buildReq("DELETE / HTTP/1.1\r\nHost: loc\r\n\r\n"), server));

  // 5. Exceeds body size (using a 10 byte body on a location with 5 byte limit)
  Location tinyLoc;
  tinyLoc._path = "/tiny";
  tinyLoc._methods.insert("POST");
  tinyLoc._client_max_body_size = 5;
  server._locations.push_back(tinyLoc);
  printResult(
      "POST /tiny (Body Too Large)",
      router.route(buildReq("POST /tiny HTTP/1.1\r\nHost: "
                            "loc\r\nContent-Length: 10\r\n\r\n1234567890"),
                   server));

  // 6. Invalid POST to static file
  printResult("POST /index.html (No Upload Dir)",
              router.route(buildReq("POST /index.html HTTP/1.1\r\nHost: "
                                    "loc\r\nContent-Length: 0\r\n\r\n"),
                           server));

  // 7. Path Traversal
  printResult(
      "GET /../../etc/passwd",
      router.route(
          buildReq("GET /../../etc/passwd HTTP/1.1\r\nHost: loc\r\n\r\n"),
          server));

  // 8. Dir without trailing slash
  printResult(
      "GET /uploads",
      router.route(buildReq("GET /uploads HTTP/1.1\r\nHost: loc\r\n\r\n"),
                   server));

  // 9. Autoindex ON
  printResult(
      "GET /uploads/",
      router.route(buildReq("GET /uploads/ HTTP/1.1\r\nHost: loc\r\n\r\n"),
                   server));

  // 10. Autoindex OFF
  printResult(
      "GET /cgi-bin/",
      router.route(buildReq("GET /cgi-bin/ HTTP/1.1\r\nHost: loc\r\n\r\n"),
                   server));

  // 11. CGI Match
  printResult(
      "GET /cgi-bin/hello.py",
      router.route(
          buildReq("GET /cgi-bin/hello.py HTTP/1.1\r\nHost: loc\r\n\r\n"),
          server));

  // 12. Valid Upload POST
  printResult("POST /uploads",
              router.route(buildReq("POST /uploads HTTP/1.1\r\nHost: "
                                    "loc\r\nContent-Length: 0\r\n\r\n"),
                           server));

  // 13. Redirect
  printResult(
      "GET /redirect",
      router.route(buildReq("GET /redirect HTTP/1.1\r\nHost: loc\r\n\r\n"),
                   server));

  // 14. DELETE existing file
  printResult(
      "DELETE /uploads/file.txt",
      router.route(
          buildReq("DELETE /uploads/file.txt HTTP/1.1\r\nHost: loc\r\n\r\n"),
          server));

  return 0;
}
