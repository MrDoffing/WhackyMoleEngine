#include "pch.h"
#include "EventListener.h"
#include "EventManager.h"

void EventListener::attachToEventSystem(EventID id)
{
	EventManager::getInstance()->attachListener(this, id);
}

void EventListener::detachFromEventSystem(EventID id)
{
	EventManager::getInstance()->detachListener(this, id);
}

bool EventListener::listening(EventID id)
{
	if (id < m_bitMask.size())
		return m_bitMask[id];
	else
		return false;
}

EventListener::~EventListener()
{
	EventManager::getInstance()->detachListener(this);
}
