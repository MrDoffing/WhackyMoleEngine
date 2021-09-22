#include "pch.h"
#include "PlayState.h"
#include "IOHandler.h"

PlayState::PlayState() : StateItem(State::PlayState)
{

}

void PlayState::init()
{
	m_formatExample = TextFormat(L"Comic Sans MS", L"", 20.0f);
	m_textExample = Text(D2D1::RectF(500.0f, 150.0f, 700.0f, 100.0f), m_formatExample.GetFormat(), L"Much cheese such wow");
	m_imageExample = Image(D2D1::RectF(700.0f, 600.0f, 1000.0f, 300.0f), L"Doge.png");
	m_buttonExample = Button(D2D1::RectF(100.0f, 600.0f, 300.0f, 550.0f), L"Click me!", 0xff9900, 1.0f, 10.0f);
	m_buttonExample.changeTextFormat(m_formatExample.GetFormat());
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
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();
	m_textExample.render();
	m_imageExample.render();
	m_buttonExample.render();
	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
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
