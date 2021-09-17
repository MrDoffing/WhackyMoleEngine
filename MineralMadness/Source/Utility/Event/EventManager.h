#pragma once
#include "Event.h"
#include "EventListener.h"

class EventManager
{
private:
	static EventManager m_this;

	std::vector<std::vector<EventListener*>> m_eventLists;

	bool containsEventID(EventID id);
public:
	static EventManager* getInstance();

	void attachListener(EventListener* listener, EventID id);
	void detachListener(EventListener* listener, EventID id);
	void detachListener(EventListener* listener);
	void dispatch(Event* event);
};
