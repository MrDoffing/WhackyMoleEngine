#pragma once
#include "IOHandler.h"
#include "GamePadHandler.h"

#define NR_OF_CONTROL_BINDINGS 12



// Use this class for user actions and remapable controls. For example "Controls::controlDown(FORWARD)" instead of "IO:keyDown(W)"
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

	Function m_bindings[NR_OF_CONTROL_BINDINGS];

	GamePadButton m_preset1[NR_OF_CONTROL_BINDINGS];
	GamePadButton m_preset2[NR_OF_CONTROL_BINDINGS];
	GamePadButton m_preset3[NR_OF_CONTROL_BINDINGS];

	bool m_usingGamePad = false;

public:
	// Singleton
	static Controls* getInstance();

	// List of supported functions. Anything added here should also be added to the bindings list.
	enum ControlFunction {
		FORWARD,
		BACKWARD,
		LEFT,
		RIGHT,
		JUMP,
		GRAPPLE,
		THROW,
		DIG,
		SCAN,
		INTERACT,
		PAUSE,
		SCOREBOARD
	};

	static DirectX::Keyboard::Keys getKeyboardBinding(ControlFunction function);
	static IO::MouseButton getMouseBinding(ControlFunction function);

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

	// Set a to use preset for the gamePad bindings
	static void setPreset(int preset);

	// Returns true if a gamePad was the last used input device, false otherwise.
	static bool usingGamePad();
	static void setUsingGamePad(bool value);

	// Returns string describing current binding for given function
	static std::wstring getBinding(ControlFunction function);

private:
	// Lists describing all buttons on all controllers
	std::wstring m_xboxButtons[GamePadButton::NR_OF_BUTTONS] = { L"A", L"B", L"X", L"Y", L"D-left", L"D-right", L"D-up", L"D-down", L"LB", L"RB", L"LT", L"RT", L"LS", L"RS", L"Start", L"View" };
	std::wstring m_playstationButtons[GamePadButton::NR_OF_BUTTONS] = { L"X", L"Circle", L"Square", L"Triangle", L"D-left", L"D-right", L"D-up", L"D-down", L"L1", L"R1", L"L2", L"R2", L"L3", L"R3", L"Options", L"Share" };
	std::wstring m_nintendoButtons[GamePadButton::NR_OF_BUTTONS] = { L"B", L"A", L"Y", L"X", L"D-left", L"D-right", L"D-up", L"D-down", L"L", L"R", L"ZL", L"ZR", L"LS", L"RS", L"Plus", L"Minus" };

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
		L"D0",
		L"D1",
		L"D2",
		L"D3",
		L"D4",
		L"D5",
		L"D6",
		L"D7",
		L"D8",
		L"D9",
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
		L"LeftWindows",
		L"RightWindows",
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
		L"",
		L"LeftShift",
		L"RightShift",
		L"LeftControl",
		L"RightControl",
		L"LeftAlt",
		L"RightAlt",
		L"BrowserBack",
		L"BrowserForward",
		L"BrowserRefresh",
		L"BrowserStop",
		L"kBrowserSearch",
		L"kBrowserFavorites",
		L"kBrowserHome",
		L"kVolumeMute",
		L"kVolumeDown",
		L"VolumeUp",
		L"MediaNextTrack",
		L"MediaPreviousTrack",
		L"MediaStop",
		L"MediaPlayPause",
		L"LaunchMail",
		L"SelectMedia",
		L"LaunchApplication1",
		L"LaunchApplication2",
		L"",
		L"",
		L"OemSemicolon",
		L"OemPlus",
		L"OemComma",
		L"OemMinus",
		L"OemPeriod",
		L"OemQuestion",
		L"OemTilde",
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
		L"OemOpenBrackets",
		L"OemPipe",
		L"OemCloseBrackets",
		L"OemQuotes",
		L"Oem8",
		L"",
		L"",
		L"OemBackslash",
		L"",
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
		L"OemCopy",
		L"OemAuto",
		L"OemEnlW",
		L"",
		L"Attn",
		L"Crsel",
		L"Exsel",
		L"EraseEof",
		L"Play",
		L"Zoom",
		L"",
		L"Pa1",
		L"OemClear",
		L""
	};
};