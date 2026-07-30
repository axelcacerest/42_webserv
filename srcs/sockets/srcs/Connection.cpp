#include "Connection.hpp"
#include "EventLoop.hpp"
#include "ResponseFactory.hpp"
#include "Router.hpp"
#include "StatusCodes.hpp"
<<<<<<< HEAD
#include "SessionManager.hpp"
=======
#include <cstddef>
>>>>>>> f1a47e5d3885ffbce9a8f7d7166be02502ae39dc

bool Connection::handleRequest(void) {
  char buffer[RECV_CHUNK];
  int bytes_read = ::recv(_fd, buffer, sizeof(buffer), 0);

  if (bytes_read == -1) {
    return (false);
  }
  if (bytes_read == 0) {
    return (false);
  }

  _req.feed(std::string(buffer, bytes_read), _config);

<<<<<<< HEAD
  if (_req.getState() == STATE_ERROR) {
	buildError(_req.getStatusCode());
  }

  if (_req.getState() == STATE_COMPLETE && _cgi_active == false) {
    Router router;
    HandlerResult res = router.route(_req, *_config);

    if (res.type == HandlerResult::CGI_EXECUTE) {
      std::string scriptPath = res.filesystem_path;
      std::string interpreter = res.cgi_interpreter.empty() ? CGI_PYTHON_PATH : res.cgi_interpreter;
      std::map<std::string, std::string> env = CgiHandler::buildCgiEnv(
          _req.getMethod(), res.path_info, scriptPath, _req.getQueryString(),
          _req.getHeaders(), _req.getBody().length(), _config->getName(),
          _config->getListen(), SERVER_ADDRESS, scriptPath, res.script_uri);
      if (_cgi.start(scriptPath, CGI_PYTHON_PATH, env) == false) {
		buildError(STATUS_INTERNAL_SERVER_ERROR);
      } else {
        _registered_fds.push_back(getCgiReadFd());
        _registered_fds.push_back(getCgiWriteFd());
        _cgi_active = true;
        _new_cgi_fds = true;
      }
    } else if (res.type == HandlerResult::STATIC_FILE) {
      _res = ResponseFactory::buildFileResponse(res.filesystem_path);
    } else if (res.type == HandlerResult::DIRECTORY_LISTING) {
      _res = ResponseFactory::buildDirectoryListingResponse(res.filesystem_path,
                                                            _req.getPath());
    } else if (res.type == HandlerResult::REDIRECT) {
      _res = ResponseFactory::buildRedirectResponse(res.redirect_code,
                                                    res.redirect_url);
    } else if (res.type == HandlerResult::FILE_UPLOAD) {
      _res = ResponseFactory::buildUploadResponse(res.filesystem_path,
                                                  _req.getBody());
    } else if (res.type == HandlerResult::FILE_DELETE) {
      _res = ResponseFactory::buildDeleteResponse(res.filesystem_path);
    } else {
      buildError(res.error_code ? res.error_code : STATUS_INTERNAL_SERVER_ERROR);
    }

    if (_req.getHeader("Connection") == "close") {
      _res.setHeader("Connection", "close");
    }
=======
  if (isRequestCompleted() && _cgi_active == false) {
	processReadyRequest();
>>>>>>> f1a47e5d3885ffbce9a8f7d7166be02502ae39dc
  }

  return (true);
}

void Connection::processReadyRequest() {

  if (_req.getState() == STATE_ERROR) {
	buildError(_req.getStatusCode());
	_res.setHeader("Connection", "close");
	return ;
  }

  HandlerResult res = Router::route(_req, *_config);

  if (res.type == HandlerResult::CGI_EXECUTE) {
	std::string scriptPath = res.filesystem_path;
	std::string interpreter = res.cgi_interpreter.empty() ?
				CGI_PYTHON_PATH : res.cgi_interpreter;
	std::string docRoot = "";
	if (res.location && !res.location->getLocRootDir().empty()) {
		docRoot = res.location->getLocRootDir();
	} else {
		docRoot = _config->getRootDir();
	}
	if (docRoot.empty()) {
		docRoot = "./";
	}
	std::map<std::string, std::string> env = CgiHandler::buildCgiEnv(
		_req.getMethod(), res.path_info, scriptPath, _req.getQueryString(),
		_req.getHeaders(), _req.getBody().length(), _config->getName(),
		_config->getListen(), SERVER_ADDRESS, res.script_uri, docRoot,
		_req.getVersion()
	);
	long timeout = res.location ? res.location->getCGITimeout() : _config->getCGITimeout();
	if (_cgi.start(scriptPath, interpreter, env, timeout) == false) {
		buildError(STATUS_INTERNAL_SERVER_ERROR);
	} else {
		_registered_fds.push_back(getCgiReadFd());
		_registered_fds.push_back(getCgiWriteFd());
		_cgi_active = true;
		_new_cgi_fds = true;
	}
  } else if (res.type == HandlerResult::STATIC_FILE) {
	_res = ResponseFactory::buildFileResponse(res.filesystem_path);
  } else if (res.type == HandlerResult::DIRECTORY_LISTING) {
	_res = ResponseFactory::buildDirectoryListingResponse(res.filesystem_path, _req.getPath());
  } else if (res.type == HandlerResult::REDIRECT) {
    _res = ResponseFactory::buildRedirectResponse(res.redirect_code,
                                                  res.redirect_url);
  } else if (res.type == HandlerResult::FILE_UPLOAD) {
    _res = ResponseFactory::buildUploadResponse(res.filesystem_path,
                                                _req.getBody(), res.created_uri);
  } else if (res.type == HandlerResult::FILE_DELETE) {
    _res = ResponseFactory::buildDeleteResponse(res.filesystem_path);
  } else {
    buildError(res.error_code ? res.error_code : STATUS_INTERNAL_SERVER_ERROR);
  }
  if (res.error_code  == STATUS_METHOD_NOT_ALLOWED && res.location) {
    std::vector<std::string> methods = res.location->getMethods();
    std::string allowed = "";
    for (size_t i = 0; i < methods.size(); i++) {
      allowed += methods[i] + (i != methods.size() - 1 ? ", " : "");
    }
    _res.setHeader("Allow", allowed);
  }
  if (_req.getHeader("Connection") == "close") {
    _res.setHeader("Connection", "close");
  }
}

bool Connection::handleResponse(void) {
  if (_write_offset == 0 && _write_buff.empty()) {
<<<<<<< HEAD
		std::string sessionId = _req.getCookie("session_id");
		if (!SessionManager::getInstance().isValidSession(sessionId)) {
			// session is missing or expired, create a new one
			sessionId = SessionManager::getInstance().createSession();
		
			std::string cookieStr = "session_id=" + sessionId + "; HttpOnly; SameSite=Strict; Max-Age=3600";

			_res.setHeader("Set-Cookie", cookieStr);
			std::cout << "[Session] New visitor, Assigned session ID: "
			<< sessionId << std::endl;

		} else {
			// session is valid
			std::cout << "[Session] Returning visitor, Valid session ID: "
			<< sessionId << std::endl;
		}
	_write_buff = _res.serialize();
=======
	if (_req.getMethod() == "HEAD") {
		_write_buff = _res.serializeHeaders();
	} else {
		_write_buff = _res.serialize();
	}
>>>>>>> f1a47e5d3885ffbce9a8f7d7166be02502ae39dc
  }

  size_t remaining = _write_buff.size() - _write_offset;

  int bytes_sent = ::send(_fd, _write_buff.c_str() + _write_offset, remaining, 0);

  if (bytes_sent == -1) {
    std::cerr << "send error" << std::endl;
    return (false);
  }
  if (bytes_sent == 0) {
    return (false);
  }

  _write_offset += bytes_sent;
  return (true);
}

Connection::Connection(int fd, Server const *config, EventLoop *loop)
    : _fd(fd), _write_offset(0), _cgi_active(false), _new_cgi_fds(false),
      _config(config), _last_activity(time(NULL)), _loop(loop) {
	_req.setMaxBodySize(_config->getMaxSize());
	_registered_fds.push_back(_fd);
}

Connection::~Connection() {
  if (_fd != -1) {
    ::close(_fd);
    _fd = -1;
  }
}

int Connection::getFd() const { return (_fd); }

size_t Connection::getWriteOffset(void) const { return (_write_offset); }

bool Connection::isRequestStarted() const {
  return (_req.getState() != STATE_REQUEST_LINE || !_req.getMethod().empty());
}

bool Connection::isRequestCompleted() const {
  return (_req.getState() == STATE_COMPLETE || _req.getState() == STATE_ERROR);
}

bool Connection::isResponseReady() const {
  if (_cgi_active) {
    return _cgi.outputComplete();
  }
  return isRequestCompleted();
}

bool Connection::handleRead(int fd) {
  _last_activity = time(NULL);

  if (fd == _fd) {
    return handleRequest();
  }
  if (_cgi_active == true && fd == getCgiReadFd()) {
    _cgi.onReadable();
    if (_cgi.getHasError() == true) {
      handleCgiError();
      return true;
    }
    if (_cgi.outputComplete() == true) {
      clearCgi();
      _res = _cgi.buildResponse();
    }
  }
  return true;
}

bool Connection::handleWrite(int fd) {
  _last_activity = time(NULL);
  if (fd == _fd) {
    if (handleResponse() == false) {
      return false;
    }
    if (_write_offset >= _write_buff.size()) {
      if (_req.getHeader("Connection") == "close" ||
          _res.getHeader("Connection") == "close") {
        return false;
      }
      reset();
	  _req.feed("", _config);
	  if (isRequestCompleted() && _cgi_active == false) {
		processReadyRequest();
	  }
      return true;
    }
    return true;
  }
  if (_cgi_active == true && fd == getCgiWriteFd()) {
    const std::string &body = _req.getBody();
    _cgi.onWritable(body);
    if (_cgi.isWriteComplete(body) == true) {
      _loop->unregisterFd(getCgiWriteFd());
      _cgi.closeStdin();
    }
  }
  return true;
}

int Connection::getCgiReadFd() const { return _cgi.getOutReadFd(); }

int Connection::getCgiWriteFd() const { return _cgi.getInWriteFd(); }

bool Connection::hasNewCgiFds() const { return _new_cgi_fds; }

void Connection::clearNewCgiFds() { _new_cgi_fds = false; }

const std::vector<int> &Connection::getRegisteredFds() const {
  return (_registered_fds);
}

bool Connection::isCgiActive() const { return (_cgi_active); }

bool Connection::isCgiTimedOut(time_t now) const {
  return (_cgi.isTimedOut(now));
}

void Connection::handleCgiTimedOut() {
  clearCgi();
  buildError(STATUS_GATEWAY_TIMEOUT);
}

bool Connection::isIdleTimedOut(time_t now) const {
  return (now - _last_activity >= _config->getIdleTimeout());
}

void Connection::handleIdleTimedOut() {
  buildError(STATUS_REQUEST_TIMEOUT);
}

void Connection::reset() {
  _cgi.killCgi();
  _req.reset();
  _res = HttpResponse();
  _write_buff.clear();
  _write_offset = 0;
  _last_activity = time(NULL);
  _cgi_active = false;
  _new_cgi_fds = false;
  _cgi.reset();
  _req.setMaxBodySize(_config->getMaxSize());
  _registered_fds.clear();
  _registered_fds.push_back(_fd);
}

void Connection::forceKillCgi() {
  _cgi.killCgi();
}

void Connection::handleCgiError() {
  clearCgi();
  buildError(STATUS_BAD_GATEWAY);
}

void Connection::clearCgi() {
  _loop->unregisterFd(getCgiReadFd());
  _loop->unregisterFd(getCgiWriteFd());
  _cgi.killCgi();
  _cgi.closeStdout();
  _cgi.closeStdin();
  _cgi_active = false;
}

void Connection::buildError(int code) {
	std::string errPath = "";
	if (_config) {
		std::string customPage = _config->getErrorPage(code);
		if (!customPage.empty()) {
			if (customPage[0] == '/') {
				const Location* loc = _config->matchLocation(customPage);
				if (loc != NULL) {
					errPath = Router::resolvePath(customPage, *loc, *_config);
				}
			} else {
				errPath = customPage;
			}
		}
		_res = ResponseFactory::buildErrorResponse(code, errPath);
	}
}