#include "SpillManager.hpp"
#include <cstddef>
#include <cstdlib>
#include "macros.hpp"

SpillManager::SpillManager() : _memory_body(""), _spill_path(""), _spilled(false), _write_fd(-1) { }

SpillManager::~SpillManager() {
	release();
}

void SpillManager::release() {
	if (_write_fd != -1) {
		::close(_write_fd);
	}

	if (_spilled && !_spill_path.empty()) {
		::unlink(_spill_path.c_str());
	}

	_spill_path.clear();
	std::string().swap(_memory_body);
	_spilled = false;
}

void SpillManager::append(const std::string& chunk) {
	if (_spilled) {
		::write(_write_fd, chunk.c_str(), chunk.length());
		return ;
	}

	_memory_body += chunk;
	
	if (_memory_body.size() > SPILL_THRESHOLD) {
		char tmp_file[] = "/tmp/webserv_spill_XXXXXX";
		_write_fd = ::mkstemp(tmp_file);
		if (_write_fd != -1) {
			_spill_path = tmp_file;
			_spilled = true;
			write(_write_fd, _memory_body.c_str(), _memory_body.length());
			std::string().swap(_memory_body);
		}
	}
}

bool SpillManager::isSpilled() const {
	return _spilled;
}

const std::string& SpillManager::getMemoryBody() const {
	return _memory_body;
}

int SpillManager::openReadFd() const {
	return ::open(_spill_path.c_str(), O_RDONLY);
}

size_t SpillManager::getSize() const {
	if (_spilled) {
		off_t current = lseek(_write_fd, 0, SEEK_CUR);
		return static_cast<size_t>(current);
		(void)current;
	}
	return _memory_body.length();
}

const std::string& SpillManager::getSpillPath() const {
	return _spill_path;
}

void SpillManager::detachSpill() {
	_spilled = false;
	_spill_path.clear();
}