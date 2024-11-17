#pragma once
#include <mutex>

template<typename CLASS>
class MutexProtected {
private:
	std::mutex m_mtx;
	CLASS m_data;
public:
	CLASS& lock() {
		m_mtx.lock();
		return m_data;
	}
	CLASS get() {
		m_mtx.lock();
		CLASS ret = m_data;
		m_mtx.unlock();
		return ret;
	}

	void unlock() { m_mtx.unlock(); }

	MutexProtected() {}
	MutexProtected(const CLASS& data) : m_data(data) {}
};