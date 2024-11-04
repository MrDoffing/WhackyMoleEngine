#include "pch.h"
#include "EventManager.h"

EventManager EventManager::m_this;

bool EventManager::containsEventID(EventID id) const
{
	return id < m_eventLists.size();
}

EventManager* EventManager::getInstance()
{
	return &m_this;
}

void EventManager::attachListener(EventListener* listener, EventID id)
{
	m_mtx.lock();
	if (!containsEventID(id))
		m_eventLists.resize(id + 1); // resize to fit id
	m_eventLists[id].push_back(listener); // add listener
	m_mtx.unlock();
}

void EventManager::detachListener(EventListener* listener, EventID id)
{
	m_mtx.lock();
	if (containsEventID(id))
	{
		for (size_t i = 0; i < m_eventLists[id].size(); i++)
		{
			if (listener == m_eventLists[id][i])
			{
				m_eventLists[id].erase(m_eventLists[id].begin() + i);
				break;
			}
		}
	}
	m_mtx.unlock();
}

void EventManager::detachListener(EventListener* listener)
{
	for (size_t i = 0; i < m_eventLists.size(); i++)
		detachListener(listener, (EventID)i);
}

void EventManager::dispatch(Event* event)
{
	m_mtx.lock();
	EventID eventId = event->getID();
	if (containsEventID(eventId)) {
		// Broadcast to listeners
		std::vector<EventListener*>* list = &m_eventLists[eventId];
		for (size_t i = 0; i < list->size(); i++)
			list->at(i)->onEvent(event);
	}
	m_mtx.unlock();
}
