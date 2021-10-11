#include "pch.h"
#include "pch.h"
#include "PlayState.h"
#include "IOHandler.h"

PlayState::PlayState() : StateItem("PlayState")
{

}

void PlayState::init()
{
	m_textFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Gogono Cocoa Mochi", 30.0f));
	m_testButton = std::unique_ptr<Button>(new Button(GridPosition(GRID_X::X1, 150.0f, GRID_Y::Y19, 50.0f), m_textFormat->GetFormat(), L"Back", 10.0f));
}

void PlayState::update(double dt)
{
	if (IO::get()->mousePressed(IO::MouseButton::MIDDLE) || IO::get()->keyPressed(DirectX::Keyboard::C))
	{
		if(IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
			IO::get()->setMouseModeAbsolute();
		else 
			IO::get()->setMouseModeRelative();
	}
	if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
		pop_one(false);

	if (m_testButton->checkMouseClick())
		pop_one(false);

	m_sceneManager.update(dt);
}

void PlayState::draw()
{
	m_sceneManager.draw();
}

void PlayState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_testButton->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void PlayState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void PlayState::pause()
{
}

void PlayState::restart()
{

}
