#pragma once
#include "Event.h"
#include "EventManager.h"

template<typename T> class TypedEvent : public Event {
public:
	EventID getID() const override;
	static EventID getEventID();
	void dispatch();
};

template<typename T>
inline EventID TypedEvent<T>::getID() const
{
	static EventID myID = Event::CreateID(); // only happens one time per class
	return myID;
}

template<typename T>
inline EventID TypedEvent<T>::getEventID()
{
	return TypedEvent<T>().getID();
}

template<typename T>
inline void TypedEvent<T>::dispatch()
{
	EventManager::getInstance()->dispatch<T>(this);
}

