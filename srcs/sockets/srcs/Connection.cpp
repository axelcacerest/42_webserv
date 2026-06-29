#include "Connection.hpp"
#include "Router.hpp"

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

    if (_req.getState() == STATE_COMPLETE && _cgi_active == false) {
        // Hardcoded test for CGI
        Router router;
        ServerBlock dummy_config;

        Location loc;
        loc._path = "/";
        loc._root = "/srcs/cgi-bin/";
        loc._methods.insert("GET");
        loc._methods.insert("POST");
        loc._cgi_ext = ".py";
        dummy_config._locations.push_back(loc);

        HandlerResult res = router.route(_req, dummy_config);
        //

        if (res.type == HandlerResult::CGI_EXECUTE) {
            std::string scriptPath = res.filesystem_path;
            std::map<std::string, std::string> env = CgiHandler::buildCgiEnv(
                _req.getMethod(), _req.getPath(), scriptPath,
                _req.getQueryString(), _req.getHeaders(),
                _req.getBody().length());
            _cgi_pipes = _cgi.start(scriptPath, CGI_PYTHON_PATH, env);
            _cgi_active = true;
            _new_cgi_fds = true;
        } else {
            _res.setStatus(res.error_code ? res.error_code : 500);
        }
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

Connection::Connection(int fd)
    : _fd(fd), _cgi_active(false), _new_cgi_fds(false) {}

Connection::~Connection() {}

int Connection::getFd() const { return (_fd); }

std::string Connection::getReadBuff(void) const { return (_read_buff); }

std::string Connection::getWriteBuff(void) const { return (_write_buff); }

size_t Connection::getWriteOffset(void) const { return (_write_offset); }

bool Connection::isRequestCompleted() const {
    return (_req.getState() == STATE_COMPLETE ||
            _req.getState() == STATE_ERROR);
}

bool Connection::isResponseReady() const {
    if (_cgi_active) {
        return _cgi.outputComplete();
    }
    return isRequestCompleted();
}

bool Connection::handleRead(int fd) {
    if (fd == _fd) {
        return handleRequest();
    } else if (_cgi_active && fd == _cgi_pipes.outRead) {
        _cgi.onReadable();
        if (_cgi.outputComplete()) {
            _cgi.reap(false);
            _res = _cgi.buildResponse();
            _cgi.closeStdout();
            _cgi_pipes.outRead = -1;
        }
    }
    return true;
}

bool Connection::handleWrite(int fd) {
    if (fd == _fd) {
        handleResponse();
        return false;
    } else if (_cgi_active && fd == _cgi_pipes.inWrite) {
        std::string body = _req.getBody();
        _cgi.onWritable(body);
        if (_cgi.isWriteComplete(body)) {
            _cgi.closeStdin();
            _cgi_pipes.inWrite = -1;
        }
    }
    return true;
}

int Connection::getCgiReadFd() const { return _cgi_pipes.outRead; }

int Connection::getCgiWriteFd() const { return _cgi_pipes.inWrite; }

bool Connection::hasNewCgiFds() const { return _new_cgi_fds; }

void Connection::clearNewCgiFds() { _new_cgi_fds = false; }
