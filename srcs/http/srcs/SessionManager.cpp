#include "SessionManager.hpp"
#include <cstddef>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <vector>

SessionManager::SessionManager() {}

SessionManager::~SessionManager() {}

SessionManager::SessionManager(const SessionManager& src) {
	*this = src;
}

SessionManager& SessionManager::operator=(const SessionManager& rhs) {
	if (this != &rhs) {
		this->_sessions = rhs._sessions;
	}
	return *this;
}

SessionManager& SessionManager::getInstance() {
	static SessionManager instance;
	return instance;
}

std::string SessionManager::createSession() {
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

	cleanup();

	std::map<std::string, time_t>::iterator it = _sessions.find(sessionId);
	if (it != _sessions.end()) {
		if (time(NULL) > it->second) {
			_sessions.erase(it);
			return false;
		}
		return true;
	}
	return false;
}

void SessionManager::cleanup() {
	time_t now = time(NULL);

	std::vector<std::string>to_delete;
	for (std::map<std::string, time_t>::iterator it = _sessions.begin();
			it != _sessions.end(); it++) {
		if (now > it->second) {
			to_delete.push_back(it->first);	
		}
	}
	for (size_t i = 0; i < to_delete.size(); i++) {
		_sessions.erase(to_delete[i]);
	}
}