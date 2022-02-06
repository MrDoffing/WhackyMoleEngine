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
struct WinModeEvent : TypedEvent<WinModeEvent>
{
	UINT width, height;
	enum WindowMode {
		Mode_Windowed,
		Mode_Borderless,
		Mode_Fullscreen
	} mode;
};

struct WinActivateAppEvent : TypedEvent<WinActivateAppEvent> 
{

};

struct WinAltEnterEvent : TypedEvent<WinAltEnterEvent>
{

};
