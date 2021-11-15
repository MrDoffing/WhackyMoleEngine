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
	void initialize();
	void update();

	static GP* getInstance();
};