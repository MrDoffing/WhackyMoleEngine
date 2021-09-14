#pragma once
#include "IOHandler.h"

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
	};

	static const int NR_OF_BINDINGS = 11;
	Function m_bindings[NR_OF_BINDINGS];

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
		PAUSE
	};

	static bool controlPressed(ControlFunction function);
	static bool controlReleased(ControlFunction function);
	static bool controlDown(ControlFunction function);
	static bool controlUp(ControlFunction function);
};