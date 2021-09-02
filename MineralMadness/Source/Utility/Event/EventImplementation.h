#pragma once
#include "TypedEvent.h"

struct WinResizeEvent : TypedEvent<WinResizeEvent> {
	UINT width, height;
};

struct KeyDownEvent : TypedEvent<KeyDownEvent> {
	int data1;
};