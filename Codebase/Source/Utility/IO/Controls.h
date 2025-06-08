#pragma once
#include "IOHandler.h"
#include "GamePadHandler.h"

// Use this class for user actions and remapable controls. For example "Controls::controlDown(UP)" instead of "IO:keyDown(W)"
class Controls {
private:
	// Singleton
	static Controls m_this;
	Controls();
	~Controls();

	// Allows for multiple bindings per function and prepares for controller support
	struct Function {
		DirectX::Keyboard::Keys m_keyboardKey;
		IO::MouseButton m_mouseButton;
		GamePadButton m_gamePadButton;
	};

public:
	// Singleton
	static Controls* getInstance();

	// List of supported functions. Anything added here should also be added to the bindings list.
	enum ControlFunction {
		UP,
		DOWN,
		LEFT,
		RIGHT,
		JUMP,
		MOVEMENT,
		PRIMARY,	//MELEE and THROWABLE based on current weapon in hand
		PRIMARY_SPECIAL,	//For example the throwable pickaxe for the pickaxe
		SCANNER,
		TOOL_SWITCH,
		ACTIVATE_POWER_UP,
		INTERACT,
		PAUSE,
		SCOREBOARD,
		CONTROLS_OVERVIEW,
		NR_OF_CONTROLS
	};

	/*
	enum ControlFunction {
		UP,
		DOWN,
		LEFT,
		RIGHT,
		JUMP,
		PRIMARY,
		PRIMARY_SPECIAL,
		SCANNER,
		SPECIAL,
		POWERUP,
		INTERACT,
		SCOREBOARD,
		PAUSE,
		SETTINGS,
		CONFIRM,
		BACK,
		NR_OF_CONTROLS
	};
	*/

	static DirectX::Keyboard::Keys getKeyboardBinding(ControlFunction function);
	static IO::MouseButton getMouseBinding(ControlFunction function);
	static GamePadButton getGamePadBinding(ControlFunction function);

	// Returns true once when button is pressed
	static bool controlPressed(ControlFunction function);
	// Returns true once when button is released
	static bool controlReleased(ControlFunction function);
	// Returns true continously while button is pressed
	static bool controlDown(ControlFunction function);
	// Returns true continously while button is not pressed
	static bool controlUp(ControlFunction function);

	// Remap one of the controls. Input the function to remap and the new key/button to use
	static void reMapControl(ControlFunction function, DirectX::Keyboard::Keys keyboardKey);
	static void reMapControl(ControlFunction function, IO::MouseButton mouseButton);
	static void reMapControl(ControlFunction function, GamePadButton gamePadButton);

	// Returns true if a gamePad was the last used input device, false otherwise.
	static bool usingGamePad();
	static void setUsingGamePad(bool value);

	// Returns string describing current controller type, including PC, primarely for UI key purposes
	static std::wstring getControllerType(ControlFunction function);

	// Returns string describing current binding for given function
	static std::wstring getBinding(ControlFunction function);
	static std::wstring getKeyboardString(ControlFunction function);
	static std::wstring getMouseString(ControlFunction function);
	static std::wstring getXboxString(ControlFunction function);
	static std::wstring getPlaystationString(ControlFunction function);
	static std::wstring getSwitchString(ControlFunction function);

	//Should be more generic rather than just xbox
	static std::wstring getGamePadString(ControlFunction function);

	// Reset default bindings
	static void resetDefaults();

	// Returns normalized X and Z movement (Y is always zero) either from keyboard, gamepad stick or gamepad button input. 
	static float3 getHorizontalMovementInput();

private:
	Function m_defaultBindings[ControlFunction::NR_OF_CONTROLS];
	Function m_bindings[ControlFunction::NR_OF_CONTROLS];
	bool m_usingGamePad = false;

	// Lists describing all buttons on all controllers (if any name gets changed, the corresponding UI icon name also have to be changed)
	std::wstring m_xboxButtons[GamePadButton::NR_OF_BUTTONS] = { L"A", L"B", L"X", L"Y", L"D-left", L"D-right", L"D-up", L"D-down", L"LB", L"RB", L"LT", L"RT", L"LS", L"RS", L"Start", L"View" };
	std::wstring m_playstationButtons[GamePadButton::NR_OF_BUTTONS] = { L"X", L"Circle", L"Square", L"Triangle", L"D-left", L"D-right", L"D-up", L"D-down", L"L1", L"R1", L"L2", L"R2", L"L3", L"R3", L"Options", L"Share" };
	std::wstring m_nintendoButtons[GamePadButton::NR_OF_BUTTONS] = { L"B", L"A", L"Y", L"X", L"D-left", L"D-right", L"D-up", L"D-down", L"L", L"R", L"ZL", L"ZR", L"LS", L"RS", L"Plus", L"Minus" };

	// List of all mouse buttons
	std::wstring m_mouseButtons[5] = { L"LMB", L"MMB", L"RMB", L"Side 1", L"Side 2" };

	// List of all keyboard keys
	std::wstring m_keyboardKeys[255] = {
		L"None",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"Back",
		L"Tab",
		L"",
		L"",
		L"",
		L"Enter",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"Pause",
		L"CapsLock",
		L"Kana",
		L"",
		L"",
		L"",
		L"Kanji",
		L"",
		L"Escape",
		L"ImeConvert",
		L"ImeNoConvert",
		L"",
		L"",
		L"Space",
		L"PageUp",
		L"PageDown",
		L"End",
		L"Home",
		L"Left",
		L"Up",
		L"Right",
		L"Down",
		L"Select",
		L"Print",
		L"Execute",
		L"PrintScreen",
		L"Insert",
		L"Delete",
		L"Help",
		L"0",
		L"1",
		L"2",
		L"3",
		L"4",
		L"5",
		L"6",
		L"7",
		L"8",
		L"9",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"A",
		L"B",
		L"C",
		L"D",
		L"E",
		L"F",
		L"G",
		L"H",
		L"I",
		L"J",
		L"K",
		L"L",
		L"M",
		L"N",
		L"O",
		L"P",
		L"Q",
		L"R",
		L"S",
		L"T",
		L"U",
		L"V",
		L"W",
		L"X",
		L"Y",
		L"Z",
		L"Left Windows",
		L"Right Windows",
		L"Apps",
		L"",
		L"Sleep",
		L"NumPad0",
		L"NumPad1",
		L"NumPad2",
		L"NumPad3",
		L"NumPad4",
		L"NumPad5",
		L"NumPad6",
		L"NumPad7",
		L"NumPad8",
		L"NumPad9",
		L"Multiply",
		L"Add",
		L"Separator",
		L"Subtract",
		L"Decimal",
		L"Divide",
		L"F1",
		L"F2",
		L"F3",
		L"F4",
		L"F5",
		L"F6",
		L"F7",
		L"F8",
		L"F9",
		L"F10",
		L"F11",
		L"F12",
		L"F13",
		L"F14",
		L"F15",
		L"F16",
		L"F17",
		L"F18",
		L"F19",
		L"F20",
		L"F21",
		L"F22",
		L"F23",
		L"F24",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"NumLock",
		L"Scroll",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"Left Shift",
		L"Right Shift",
		L"Left Control",
		L"Right Control",
		L"Left Alt",
		L"Right Alt",
		L"Browser Back",
		L"Browser Forward",
		L"Browser Refresh",
		L"Browser Stop",
		L"Browser Search",
		L"Browser Favorites",
		L"Browser Home",
		L"Volume Mute",
		L"Volume Down",
		L"Volume Up",
		L"Media Next Track",
		L"Media Previous Track",
		L"Media Stop",
		L"Media Play Pause",
		L"Launch Mail",
		L"Select Media",
		L"Launch App 1",
		L"Launch App 2",
		L"",
		L"",
		L"Semicolon",
		L"Plus",
		L"Comma",
		L"Minus",
		L"Period",
		L"Question",
		L"Tilde",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"OpenBrackets",
		L"Pipe",
		L"CloseBrackets",
		L"Quotes",
		L"OEM8",
		L"",
		L"",
		L"Backslash",
		L"<",
		L"",
		L"ProcessKey",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"",
		L"Copy",
		L"Auto",
		L"EnlW",
		L"",
		L"Attn",
		L"Crsel",
		L"Exsel",
		L"EraseEof",
		L"Play",
		L"Zoom",
		L"",
		L"Pa1",
		L"Clear",
		L""
	};
};