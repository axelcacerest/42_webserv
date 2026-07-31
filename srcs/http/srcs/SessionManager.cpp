#include "SessionManager.hpp"
#include "macros.hpp"
#include <cstddef>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <vector>

SessionManager::SessionManager() : _lastCleanup(time(NULL)) {}

SessionManager::~SessionManager() {}

SessionManager::SessionManager(const SessionManager& src) {
	*this = src;
}

SessionManager& SessionManager::operator=(const SessionManager& rhs) {
	if (this != &rhs) {
		this->_sessions = rhs._sessions;
		this->_lastCleanup = rhs._lastCleanup;
	}
	return *this;
}

SessionManager& SessionManager::getInstance() {
	static SessionManager instance;
	return instance;
}

std::string SessionManager::createSession() {
	if (_sessions.size() >= MAX_SESSIONS) {
		cleanup(true);
		
		if (_sessions.size() >= MAX_SESSIONS) {
			return "";
		}
	}

	char buffer[16];

	std::ifstream urandom("/dev/urandom", std::ios::in | std::ios::binary);
	if (!urandom) {
		return "";
	}
	if (!urandom.read(buffer, 16)) {
		return "";
	}
	urandom.close();

	std::ostringstream oss;
	oss << std::hex << std::setfill('0');
	for (size_t i = 0; i < 16; i++) {
		oss << std::setw(2) << (static_cast<int>(buffer[i]) & 0xFF);
	}
	std::string sessionId = oss.str();

	_sessions[sessionId] = time(NULL) + 3600;

	return sessionId;
}

bool SessionManager::isValidSession(const std::string& sessionId) {
	if (sessionId.empty()) {
		return false;
	}

	cleanup(false);

	std::map<std::string, time_t>::iterator it = _sessions.find(sessionId);
	if (it != _sessions.end()) {
		if (time(NULL) > it->second) {
			_sessions.erase(it);

			return false;
		}
		
		touchSession(sessionId);
		
		return true;
	}

	return false;
}

void SessionManager::touchSession(const std::string& sessionId) {
	std::map<std::string, time_t>::iterator it = _sessions.find(sessionId);
	if (it != _sessions.end()) {
		it->second = time(NULL) + 3600;
	}
}

void SessionManager::cleanup(bool force) {
	time_t now = time(NULL);
	if (!force && now < _lastCleanup + SESSION_CLEANUP_INTERVAL_S)
		return ;

	_lastCleanup = now;

	for (std::map<std::string, time_t>::iterator it = _sessions.begin(); it != _sessions.end(); ) {
		if (now > it->second) {
			_sessions.erase(it++);
		} else {
			++it;
		}
	}
}