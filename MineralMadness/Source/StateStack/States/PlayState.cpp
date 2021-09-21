#include "pch.h"
#include "PlayState.h"
#include "IOHandler.h"

PlayState::PlayState() : StateItem(State::PlayState)
{

}

void PlayState::init()
{
}

void PlayState::update(double dt)
{
	if (IO::get()->mousePressed(IO::MouseButton::MIDDLE)) 
	{
		if(IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
			IO::get()->setMouseModeAbsolute();
		else 
			IO::get()->setMouseModeRelative();
	}

	m_sceneManager.update(dt);
}

void PlayState::draw()
{
	m_sceneManager.draw();
}

void PlayState::drawUI()
{
	//m_textExample.render();
}

void PlayState::play()
{
	IO::get()->setMouseModeAbsolute();

	m_sceneManager.load("");
}

void PlayState::pause()
{
}

void PlayState::restart()
{
}
