#pragma once
#include "TypedEvent.h"

struct WinResizeEvent : TypedEvent<WinResizeEvent> {
	UINT width, height;
};

struct WinModeWindowed : TypedEvent<WinModeWindowed> {
};

struct WinModeBorderless : TypedEvent<WinModeBorderless> {
};

struct WinModeFullscreen : TypedEvent<WinModeFullscreen> {
};

struct WinActivateApp : TypedEvent<WinActivateApp> {
};