#include "pch.h"
#include "Event.h"
#include "EventManager.h"

int Event::s_idCounter = 0;

EventID Event::CreateID()
{
	return (EventID)s_idCounter++;
}