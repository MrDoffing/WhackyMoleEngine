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

enum PlaystaionButton {
	CROSS,
	CIRCLE,
	SQUARE,
	TRIANGLE,
	D_LEFT,
	D_RIGHT,
	D_UP,
	D_DOWN,
	L1,
	R1,
	L2,
	R2,
	L3,
	R3,
	OPTIONS,
	SHARE,
	NR_OF_BUTTONS,
	EMPTY
};

enum SwitchButton {
	B,
	A,
	Y,
	X,
	D_LEFT,
	D_RIGHT,
	D_UP,
	D_DOWN,
	L,
	R,
	ZL,
	ZR,
	LS,
	RS,
	PLUS,
	MINUS,
	NR_OF_BUTTONS,
	EMPTY
};

enum ConsoleType {
	XBOX,
	PLAYSTATION,
	SWITCH,
	KEYBOARD,
	MOUSE,
	DYNAMIC,
	NR_OF_CONSOLES,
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
