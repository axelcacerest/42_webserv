#ifndef SESSIONMANAGER_HPP
#define SESSIONMANAGER_HPP

#include <string>
#include <map>
#include <ctime>

class SessionManager {
	private:
		std::map<std::string, time_t> _sessions;
		SessionManager();
		~SessionManager();
		SessionManager(const SessionManager& src);
		SessionManager& operator=(const SessionManager& rhs);

		public:
			static SessionManager& getInstance();
			std::string createSession();
			bool isValidSession(const std::string& sessionId);
			void cleanup();
};

#endif