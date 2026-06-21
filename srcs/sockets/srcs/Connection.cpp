#include "Connection.hpp"

bool Connection::handleRequest(void) {
    char buffer[RECV_CHUNK] = {0};

    int bytes_read = ::recv(_fd, buffer, sizeof(buffer), 0);

    if (bytes_read == -1) {
        std::cerr << "recv error: " << ::strerror(errno) << std::endl;
        return (false);
    } else if (bytes_read == 0) {
        std::cout << "Client " << _fd << " disconnected." << std::endl;
        return (false);
    }
    _read_buff += buffer;

    std::cout << "Message from client: " << _read_buff << std::endl;
    return (true);
}

bool Connection::handleResponse(void) {
    std::string body = "<html><body><h1>Hello Webserv!</h1></body></html>";
    std::string response = "HTTP/1.1 200 OK\r\n"
                           "Content-Type: text/html\r\n"
                           "Content-Length: "
                           "49"
                           "\r\n"
                           "Connection: keep-alive\r\n"
                           "Server: webserv/1.0\r\n"
                           "\r\n" +
                           body;

    if (::send(_fd, response.c_str(), response.size(), 0) == -1) {
        if (errno == EPIPE) {
            std::cerr << "Client disconnected (EPIPE)." << std::endl;
        }
        std::cerr << "send error: " << ::strerror(errno) << std::endl;
    }
	return (true);
}

Connection::Connection(int fd) : _fd(fd) {}

Connection::~Connection() {}

int Connection::getFd() const { return (_fd); }

std::string Connection::getReadBuff(void) const { return (_read_buff); }

std::string Connection::getWriteBuff(void) const { return (_write_buff); }

size_t Connection::getWriteOffset(void) const { return (_write_offset); }
