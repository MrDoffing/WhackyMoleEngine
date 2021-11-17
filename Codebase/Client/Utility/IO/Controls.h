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
		GP::GamePadButton m_gamePadButton;
	};

	Function m_bindings[NR_OF_CONTROL_BINDINGS];

	GP::GamePadButton m_preset1[NR_OF_CONTROL_BINDINGS];
	GP::GamePadButton m_preset2[NR_OF_CONTROL_BINDINGS];
	GP::GamePadButton m_preset3[NR_OF_CONTROL_BINDINGS];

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
	static void reMapControl(ControlFunction function, GP::GamePadButton gamePadButton);

	// Set a to use preset for the gamePad bindings
	static void setPreset(int preset);
	
	// Returns true if a gamePad was the last used input device, false otherwise.
	static bool usingGamePad();
	static void setUsingGamePad(bool value);
};