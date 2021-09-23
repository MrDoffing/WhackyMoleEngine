#include "pch.h"
#include "PlayState.h"
#include "IOHandler.h"

PlayState::PlayState() : StateItem("PlayState")
{

}

void PlayState::init()
{
	// All UI has to be constructed, this is an example for how they all get created.
	// They can all still be fully customized afterwards using their own functions.
	m_formatExample = std::unique_ptr<TextFormat>(new TextFormat(L"Comic Sans MS", L"", 20.0f));

	m_textExample = std::unique_ptr<Text>(new Text(D2D1::RectF(500.0f, 100.0f, 800.0f, 150.0f), m_formatExample->GetFormat(), L"Hello I am a text object"));
	m_imageExample = std::unique_ptr<Image>(new Image(D2D1::RectF(700.0f, 300.0f, 1000.0f, 600.0f), L"Doge.png"));
	m_buttonExample = std::unique_ptr<Button>(new Button(D2D1::RectF(100.0f, 550.0f, 300.0f, 600.0f), m_formatExample->GetFormat(), L"BUTTON", 10.0f));
	m_checkboxExample = std::unique_ptr<Checkbox>(new Checkbox(D2D1::RectF(600.0f, 600.0f, 625.0f, 625.0f), m_formatExample->GetFormat(), L"CHECKBOX", 200.0f));

	m_formatSliderExample = std::unique_ptr<TextFormat>(new TextFormat(L"Comic Sans MS", L"", 11.0f));
	m_sliderExample = std::unique_ptr<Slider>(new Slider(D2D1::RectF(800.0f, 200.0f, 1000.0f, 215.0f), m_formatExample->GetFormat(), m_formatSliderExample->GetFormat(), L"SLIDER", 200.0f));

	m_textX = std::unique_ptr<Text>(new Text(D2D1::RectF(10.0f, 150.0f, 100.0f, 100.0f), m_formatExample->GetFormat(), L""));
	m_textY = std::unique_ptr<Text>(new Text(D2D1::RectF(10.0f, 300.0f, 100.0f, 250.0f), m_formatExample->GetFormat(), L""));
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
	if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
		pop_one(false);

	if (m_buttonExample->checkMouseClick()) 
	{
		//If button is pressed, do something here
	}


	m_textX->changeText(std::to_wstring(IO::get()->getMouseCoordinates().x));
	m_textY->changeText(std::to_wstring(IO::get()->getMouseCoordinates().y));
	m_sceneManager.update(dt);
}

void PlayState::draw()
{
	m_sceneManager.draw();
}

void PlayState::drawUI()
{
	// All UI drawcalls have to happen inbetween BeginDraw() and EndDraw()
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();
	m_textExample->render();
	m_imageExample->render();
	m_buttonExample->render();
	m_checkboxExample->render();
	m_sliderExample->render();
	m_textX->render();
	m_textY->render();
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
