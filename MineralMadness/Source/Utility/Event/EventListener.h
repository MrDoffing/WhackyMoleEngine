#pragma once
#include "Event.h"
#include <vector>

using namespace std;

class EventListener {
protected:
	vector<bool> m_bitMask;
protected:
	void attachToEventSystem(EventID id);
	void detachFromEventSystem(EventID id);
public:
	bool listening(EventID id);
	template<typename T> void attach();
	template<typename T> void detach();

	virtual void onEvent(const Event* e) = 0;

	~EventListener();
};

template<typename T>
inline void EventListener::attach()
{
	// update local listening mask
	EventID id = T::getEventID();
	if (id >= m_bitMask.size())
		m_bitMask.resize(id + 1);
	m_bitMask[id] = true;

	// push listener to event manager
	attachToEventSystem(id);
}

template<typename T>
inline void EventListener::detach()
{
	// update local listening mask
	EventID id = T::getEventID();
	if (id >= m_bitMask.size())
		return;
	m_bitMask[id] = false;

	// remove listener from event type
	detachFromEventSystem(id);
}
