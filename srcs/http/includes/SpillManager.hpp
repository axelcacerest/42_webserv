#ifndef SPILLMANAGER_HPP
#define SPILLMANAGER_HPP

#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>

class SpillManager {
	private:
		std::string _memory_body;
		std::string _spill_path;
		bool _spilled;
		int _write_fd;
		SpillManager(const SpillManager& src);
		SpillManager& operator=(const SpillManager& rhs);

	public:
		SpillManager();
		~SpillManager();
		void append(const std::string& chunk);
		void release();
		bool isSpilled() const;
		const std::string& getMemoryBody() const;
		int openReadFd() const;
		size_t getSize() const;
		const std::string& getSpillPath() const;
		void detachSpill();
};

#endif