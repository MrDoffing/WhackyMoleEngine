#include "pch.h"
#include "pch.h"
#include "PlayState.h"
#include "IOHandler.h"

PlayState::PlayState() : StateItem("PlayState")
{

}

void PlayState::init()
{
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_testButton = std::make_unique<Button>(GridPosition(150.0f, GRID_X::X20, 50.0f, GRID_Y::Y20), textFormat, L"Back", 10.0f);
	m_Healthbar = std::make_unique<Healthbar>(GridPosition(GRID_X::X1, 300.0f, GRID_Y::Y19, 25.0f), 75.0f, 100.0f);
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

	m_Healthbar->render();
	m_testButton->render();
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE) 
	{
		m_crosshair.render();
	}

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
