#pragma once

class GP
{
private:
	static GP m_this;

	std::unique_ptr<DirectX::GamePad> m_gamePad;
	DirectX::GamePad::State m_gamePadState;
	DirectX::GamePad::ButtonStateTracker m_gamePadTracker;

	GP();

public:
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
		VIEW
	};


	void initialize();
	void update();

	

	// Returns true once when gamePad is pressed
	bool gamePadPressed(GP::GamePadButton button);
	// Returns true once when gamePad is released
	bool gamePadReleased(GP::GamePadButton button);
	// Returns true continously while gamePad is pressed
	bool gamePadDown(GP::GamePadButton button);
	// Returns true continously while gamePad is not pressed
	bool gamePadUp(GP::GamePadButton button);

	float leftStickX();
	float leftStickY();
	float rightStickX();
	float rightStickY();

	static GP* getInstance();
};