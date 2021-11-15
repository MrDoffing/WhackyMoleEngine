#include "pch.h"
#include "GamePadHandler.h"
#include "ErrorLogger.h"
#include "Graphics.h"

GP GP::m_this;

GP::GP()
{
	m_gamePadState = DirectX::GamePad::State();
}

GP* GP::getInstance()
{
	return &m_this;
}

void GP::initialize()
{
	//Gamepad
	m_gamePad = std::make_unique<DirectX::GamePad>(DirectX::GamePad());
}

void GP::update()
{
	m_gamePadState = m_gamePad->GetState(0);
	if (m_gamePadState.IsConnected())
	{
		m_gamePadTracker.Update(m_gamePadState);
		if (m_gamePadTracker.a)
			std::cout << "Yes\n";
	}
}


