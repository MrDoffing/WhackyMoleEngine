#pragma once
#include "TypedEvent.h"

struct WinResizeEvent : TypedEvent<WinResizeEvent> {
	UINT width, height;
};

struct WinModeWindowedEvent : TypedEvent<WinModeWindowedEvent> {
};

struct WinModeBorderlessEvent : TypedEvent<WinModeBorderlessEvent> {
};

struct WinModeFullscreenEvent : TypedEvent<WinModeFullscreenEvent> {
};

struct WinActivateAppEvent : TypedEvent<WinActivateAppEvent> {
};