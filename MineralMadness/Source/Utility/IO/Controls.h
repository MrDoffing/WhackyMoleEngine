#pragma once
#include "IOHandler.h"

// Use this class for user actions and remapable controls. For example "Controls::controlDown(FORWARD)" instead of "IO:keyDown(W)"
class Controls {
private:
	// Singleton
	static Controls m_this;
	Controls();
	~Controls();

	DirectX::Keyboard::Keys m_forward;
	DirectX::Keyboard::Keys m_backward;
	DirectX::Keyboard::Keys m_left;
	DirectX::Keyboard::Keys m_right;
	DirectX::Keyboard::Keys m_jump;
	DirectX::Keyboard::Keys m_pause;

	struct Function {
		DirectX::Keyboard::Keys keyboardKey;
		IO::MouseButton mouseButton;
	};

	Function m_bindings[6];

public:
	// Singleton
	static Controls* getInstance();
	
	enum ControlFunction {
		FORWARD, 
		BACKWARD, 
		LEFT, 
		RIGHT, 
		JUMP, 
		PAUSE
	};

	static bool controlPressed(ControlFunction function);
	static bool controlReleased(ControlFunction function);
	static bool controlDown(ControlFunction function);
	static bool controlUp(ControlFunction function);

	//const DirectX::Keyboard::Keys getKey(ControlFunction function);
};