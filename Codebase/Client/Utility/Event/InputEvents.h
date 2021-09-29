#pragma once
#include "TypedEvent.h"

// This is where all input related events are stored.
// They are only seperated from other events for readability and nothing else.
// Anything releated to mouse and keyboard goes here.
// Currently no keyboard events are here as the IOHandler was still under construction.

//
struct KeyboardEvent : TypedEvent<KeyboardEvent> 
{

};

// Mouse even for when a button gets pressed
struct MousePressEvent : TypedEvent<MousePressEvent> 
{
	//middle, left, right
	//where it was clicked
};

// Mouse event for when a button gets released
struct MouseReleaseEvent : TypedEvent<MouseReleaseEvent> 
{
	//middle, left, right
	//where it was released
};

// Mouse event for when a button is being held down
struct MouseHoldEvent : TypedEvent<MouseHoldEvent> 
{
	//middle, left, right
	//where it was being held
};

// Mouse event for when scroll wheel is being used for other than clicking
struct MouseScrollWheelEvent : TypedEvent<MouseScrollWheelEvent> 
{
	//Direction
	//Mouse position
};

// Mouse event for where mouse currently is on the screen in pixels
struct MouseMovementAbsoluteEvent : TypedEvent<MouseMovementAbsoluteEvent> 
{
	//where mouse currently is in pixels
};

// Mouse event for fetching relative mouse coordinates
struct MouseMovementRecativeEvent : TypedEvent<MouseMovementRecativeEvent> 
{
	//where mouse currently is in pixels
};