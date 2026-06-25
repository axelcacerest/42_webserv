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

	_req.feed(std::string(buffer));

	if (_req.getState() == STATE_COMPLETE) {
        // route the request (redirect, static file or GCI)
	}

    return (true);
}

bool Connection::handleResponse(void) {
    std::string result;

	// receive the response from the router
	
	result = _res.serialize();
	
    if (::send(_fd, result.c_str(), result.size(), 0) == -1) {
        if (errno == EPIPE) {
            std::cerr << "on send: Client disconnected (EPIPE)." << std::endl;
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

bool Connection::isRequestCompleted() const {
	return (_req.getState() == STATE_COMPLETE || _req.getState() == STATE_ERROR);
}
