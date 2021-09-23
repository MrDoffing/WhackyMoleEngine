#include "pch.h"
#include "StartUIState.h"
#include "IOHandler.h"

StartUIState::StartUIState() : StateItem("StartUIState")
{
	
}

void StartUIState::init()
{
	m_textFormat = TextFormat(L"Comic Sans MS", L"", 20.0f);

	m_doge = Image(D2D1::RectF(700.0f, 100.0f, 1000.0f, 400.0f), L"Doge.png");
	m_backButton = Button(D2D1::RectF(100.0f, 550.0f, 300.0f, 600.0f), m_textFormat.GetFormat(), L"BACK", 10.0f);
	m_checkbox1 = Checkbox(D2D1::RectF(275.0f, 275.0f, 300.0f, 300.0f), m_textFormat.GetFormat(), L"Checkbox 1", 200.0f);
	m_checkbox2 = Checkbox(D2D1::RectF(550.0f, 275.0f, 575.0f, 300.0f), m_textFormat.GetFormat(), L"Checkbox 2", 200.0f);
	m_textX = Text(D2D1::RectF(100.0f, 150.0f, 300.0f, 100.0f), m_textFormat.GetFormat(), L"");
	m_textY = Text(D2D1::RectF(350.0f, 150.0f, 550.0f, 100.0f), m_textFormat.GetFormat(), L"");

	m_dogeText[0] = Text(D2D1::RectF(590.0f, 125.0f, 890.0f, 175.0f), m_textFormat.GetFormat(), L"such UI");
	m_dogeText[0].changeColor(0x33FF46, 1.0f);
	m_dogeText[1] = Text(D2D1::RectF(780.0f, 170.0f, 1080.0f, 220.0f), m_textFormat.GetFormat(), L"very checkbox");
	m_dogeText[1].changeColor(0xFF3333, 1.0f);
	m_dogeText[2] = Text(D2D1::RectF(650.0f, 370.0f, 950.0f, 420.0f), m_textFormat.GetFormat(), L"much slider");
	m_dogeText[2].changeColor(0xFFEF03, 1.0f);
	m_textFormat.changeFontSize(15.0f);
	m_dogeText[3] = Text(D2D1::RectF(600.0f, 320.0f, 900.0f, 370.0f), m_textFormat.GetFormat(), L"many button");
	m_dogeText[3].changeColor(0x336BFF, 1.0f);
	m_textFormat.changeFontSize(25.0f);
	m_dogeText[4] = Text(D2D1::RectF(700.0f, 300.0f, 1100.0f, 350.0f), m_textFormat.GetFormat(), L"wow");
}

void StartUIState::update(double dt)
{
	m_textX.changeText(std::to_wstring(IO::get()->getMouseCoordinates().x));
	m_textY.changeText(std::to_wstring(IO::get()->getMouseCoordinates().y));

	if (m_backButton.checkMouseClick())
	{
		pop_one(false);
	}
}

void StartUIState::draw()
{
}

void StartUIState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_backButton.render();
	m_doge.render();
	m_checkbox1.render();
	m_checkbox2.render();
	m_textX.render();
	m_textY.render();

	for (int i = 0; i < 5; i++)
		m_dogeText[i].render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void StartUIState::play()
{
}

void StartUIState::pause()
{
}

void StartUIState::restart()
{
}
