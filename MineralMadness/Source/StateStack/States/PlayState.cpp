#include "pch.h"
#include "PlayState.h"
#include "IOHandler.h"

PlayState::PlayState() : StateItem(State::PlayState)
{

}

void PlayState::init()
{
	m_formatExample = TextFormat(L"Comic Sans MS", L"", 30.0f);
	m_textExample = Text(D2D1::RectF(500.0f, 150.0f, 700.0f, 100.0f), m_formatExample.GetFormat(), L"Much cheese such wow");
	//m_imageExample = Image(D2D1::RectF(700.0f, 300.0f, 1000.0f, 600.0f), L"Doge.png");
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
	m_textExample.render();
	//m_imageExample.render();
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
