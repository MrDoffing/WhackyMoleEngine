#pragma once
#include "TypedEvent.h"
#include "ScreenMode.h"

// Event for when window get resized
struct WinResizeEvent : TypedEvent<WinResizeEvent>
{
	UINT width = 0, height = 0;
};

// Event for delegating the window size
struct DelegateResolutionEvent : TypedEvent<DelegateResolutionEvent>
{
	UINT clientWidth = 0, clientHeight = 0;
	UINT prevClientWidth = 0, prevClientHeight = 0;
};

// Events for the various window formats
struct WinModeEvent : TypedEvent<WinModeEvent>
{
	UINT width = 1280, height = 720;
	ScreenMode mode = ScreenMode::Screen_Windowed;
};

struct WinActivateAppEvent : TypedEvent<WinActivateAppEvent>
{

};

struct WinAltEnterEvent : TypedEvent<WinAltEnterEvent>
{

};
