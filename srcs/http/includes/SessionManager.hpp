#ifndef SESSIONMANAGER_HPP
#define SESSIONMANAGER_HPP

#include <string>
#include <map>
#include <ctime>

class SessionManager {
	private:
		std::map<std::string, time_t> _sessions;
		time_t _lastCleanup;
		unsigned int _rng_state;
		unsigned int getRandomInt();
		SessionManager();
		~SessionManager();
		SessionManager(const SessionManager& src);
		SessionManager& operator=(const SessionManager& rhs);

		public:
			static SessionManager& getInstance();
			std::string createSession();
			bool isValidSession(const std::string& sessionId);
			void cleanup(bool force);
			void touchSession(const std::string& sessionId);
};

#endif