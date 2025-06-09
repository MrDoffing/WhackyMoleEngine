#pragma once

enum GamePadButton {
	A,
	B,
	X,
	Y,
	D_LEFT,
	D_RIGHT,
	D_UP,
	D_DOWN,
	LB,
	RB,
	LT,
	RT,
	LS,
	RS,
	START,
	VIEW,
	NR_OF_BUTTONS,
	EMPTY
};

enum class ConsoleType {
	MOUSE,
	KEYBOARD,
	XBOX,
	PLAYSTATION,
	SWITCH,
	NR_OF_CONSOLES,
	DYNAMIC,
	EMPTY,
};

enum ControllerType {
	XBOX,
	DS4,
	DS5,
	JOY_CON,
	SWITCH_PRO,
	NONE,
	NR_OF_TYPES
};
