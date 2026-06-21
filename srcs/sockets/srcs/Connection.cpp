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

Connection::Connection(int fd) : _fd(fd) {}

Connection::~Connection() {}

int Connection::getFd() const { return (_fd); }

std::string Connection::getReadBuff(void) const { return (_read_buff); }

std::string Connection::getWriteBuff(void) const { return (_write_buff); }

size_t Connection::getWriteOffset(void) const { return (_write_offset); }
