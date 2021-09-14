#pragma once
#include "TypedEvent.h"

// Event for when window get resized
struct WinResizeEvent : TypedEvent<WinResizeEvent> {
	UINT width, height;
};

// Events for the various window formats
struct WinModeWindowedEvent : TypedEvent<WinModeWindowedEvent> {
};

struct WinModeBorderlessEvent : TypedEvent<WinModeBorderlessEvent> {
};

struct WinModeFullscreenEvent : TypedEvent<WinModeFullscreenEvent> {
};


// Event for?
struct WinActivateAppEvent : TypedEvent<WinActivateAppEvent> {
};
