#include "../includes/Router.hpp"
#include "../../http/includes/Request.hpp"
#include <iostream>

int main() {
    Request req;
    req.feed("GET /../../etc/passwd HTTP/1.1\r\nHost: loc\r\n\r\n");
    std::cout << "Parsed Path: " << req.getPath() << std::endl;
    return 0;
}
