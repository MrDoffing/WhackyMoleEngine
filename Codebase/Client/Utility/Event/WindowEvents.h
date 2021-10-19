#pragma once
#include "TypedEvent.h"

// Event for when window get resized
struct WinResizeEvent : TypedEvent<WinResizeEvent> 
{
	UINT width = 0, height = 0;
};

// Event for delegating the window size
struct DelegateResolutionEvent : TypedEvent<DelegateResolutionEvent>
{
	UINT clientWidth = 0, clientHeight = 0;
};

// Events for the various window formats
struct WinModeWindowedEvent : TypedEvent<WinModeWindowedEvent> 
{

};

struct WinModeBorderlessEvent : TypedEvent<WinModeBorderlessEvent> 
{

};

struct WinModeFullscreenEvent : TypedEvent<WinModeFullscreenEvent> 
{

};

struct WinActivateAppEvent : TypedEvent<WinActivateAppEvent> 
{

};
