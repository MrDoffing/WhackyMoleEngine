#pragma once

class ThreadedResourceItem {
public:
	virtual void onLoad() = 0;

};

template<typename STRUCT>
class ThreadedResource {
private:
	std::unique_ptr<STRUCT> m_data;
	bool m_loaded = false; // specifies if done loading
	bool m_empty = true; // specifies if data is empty
	mutable std::mutex m_mtx;

private:
	template<typename... Args>
	void threadLoad(Args... args);

public:
	bool isLoaded() const;

	template<typename... Args>
	void load(Args... args);
	template<typename... Args>
	void loadAsynchronous(Args... args);
	void clear();
	bool isEmpty() const;

	STRUCT* operator->();
	STRUCT* operator->() const;
	STRUCT& operator*();
	STRUCT& operator*() const;
};

template<typename STRUCT>
inline bool ThreadedResource<STRUCT>::isLoaded() const
{
	bool loaded = false;
	m_mtx.lock();
	loaded = m_loaded;
	m_mtx.unlock();
	return loaded;
}

template<typename STRUCT>
inline STRUCT* ThreadedResource<STRUCT>::operator->()
{
	return m_data.get();
}

template<typename STRUCT>
inline STRUCT* ThreadedResource<STRUCT>::operator->() const
{
	return m_data.get();
}

template<typename STRUCT>
inline STRUCT& ThreadedResource<STRUCT>::operator*()
{
	return *m_data;
}

template<typename STRUCT>
inline STRUCT& ThreadedResource<STRUCT>::operator*() const
{
	return *m_data;
}

template<typename STRUCT>
template<typename ...Args>
inline void ThreadedResource<STRUCT>::threadLoad(Args ...args)
{
	m_data = std::make_unique<STRUCT>(args...); // constructor
	ThreadedResourceItem* item = dynamic_cast<ThreadedResourceItem*>(m_data.get());
	if (item != nullptr)
		item->onLoad(); // call onLoad if derived from 'ThreadedResourceItem' class
	// mark as loaded
	m_mtx.lock();
	m_loaded = true;
	m_mtx.unlock();
}

template<typename STRUCT>
template<typename ...Args>
inline void ThreadedResource<STRUCT>::load(Args ...args)
{
	clear();
	m_empty = false;
	std::thread thd(&ThreadedResource::threadLoad<Args...>, this, args...);
	thd.detach();
}

template<typename STRUCT>
template<typename ...Args>
inline void ThreadedResource<STRUCT>::loadAsynchronous(Args ...args)
{
	clear();
	m_empty = false;
	ThreadedResource::threadLoad<Args...>(args...);
}

template<typename STRUCT>
inline void ThreadedResource<STRUCT>::clear()
{
	if (isLoaded())
	{
		m_loaded = false;
		m_empty = true;
		m_data.reset();
	}
}

template<typename STRUCT>
inline bool ThreadedResource<STRUCT>::isEmpty() const
{
	return m_empty;
}
