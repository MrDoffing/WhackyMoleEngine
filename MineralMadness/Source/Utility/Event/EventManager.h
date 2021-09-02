#pragma once
#include <windows.h>
#include <vector>
#include "Event.h"
#include "EventListener.h"

using namespace std;

class EventManager
{
private:
	static EventManager m_this;

	vector<vector<EventListener*>> m_eventLists;

	bool containsEventID(EventID id);
public:
	static EventManager* getInstance();

	void attachListener(EventListener* listener, EventID id);
	void detachListener(EventListener* listener, EventID id);
	void detachListener(EventListener* listener);
	void dispatch(Event* event);
};
