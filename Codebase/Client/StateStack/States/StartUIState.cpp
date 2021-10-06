#include "pch.h"
#include "StartUIState.h"
#include "IOHandler.h"

StartUIState::StartUIState() : StateItem("StartUIState")
{
	
}

void StartUIState::init()
{
	// All UI has to be constructed, this is an example for how they all get created.
	// They can all still be fully customized afterwards using their own functions.

	// Create the most common formats we will use
	m_buttonTextFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Gogono Cocoa Mochi", 30.0f));
	m_titleTextFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Gogono Cocoa Mochi", 25.0f));
	m_titleTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_textBodyFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Blogger Sans", 16.0f));
	m_textBodyFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_dropDownBodyFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Blogger Sans", 18.0f));
	m_dropDownBodyFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	// Create image
	m_doge = std::unique_ptr<Image>(new Image(GridPosition(GRID_X::X11, GRID_X::X16, GRID_Y::Y2, GRID_Y::Y11), L"Doge.png"));

	// Create button
	m_backButton = std::unique_ptr<Button>(new Button(D2D1::RectF(50.0f, 550.0f, 250.0f, 600.0f), m_buttonTextFormat->GetFormat(), L"BACK", 10.0f));

	// Create checkbox
	m_checkbox1 = std::unique_ptr<Checkbox>(new Checkbox(GridPosition(GRID_X::X5, GRID_X::X6, GRID_Y::Y8, GRID_Y::Y9), m_titleTextFormat->GetFormat(), L"Checkbox 1", 150.0f));
	m_checkbox2 = std::unique_ptr<Checkbox>(new Checkbox(GridPosition(GRID_X::X9, GRID_X::X10, GRID_Y::Y8, GRID_Y::Y9), m_titleTextFormat->GetFormat(), L"Checkbox 2", 150.0f));

	// Create slider
	m_sliderExample = std::unique_ptr<Slider>(new Slider(GridPosition(GRID_X::X5, GRID_X::X10, GRID_Y::Y10, GRID_Y::Y11), m_titleTextFormat->GetFormat(), m_textBodyFormat->GetFormat(), L"SLIDER", 50.0f, 150.0f, 150.0f));
	
	// Create dropDown
	m_dropDownExample = std::unique_ptr<DropDownSelection>(new DropDownSelection(GridPosition(GRID_X::X5, GRID_X::X10, GRID_Y::Y12, GRID_Y::Y13), m_titleTextFormat->GetFormat(), m_dropDownBodyFormat->GetFormat(), L"DROP DOWN", L"100x200", 150.0f));
	m_dropDownExample->addDropDownOption(L"Hello there", m_dropDownBodyFormat->GetFormat());
	m_dropDownExample->addDropDownOption(L"300x600", m_dropDownBodyFormat->GetFormat());
	m_dropDownExample->addDropDownOption(L"Look at me, I am an option", m_dropDownBodyFormat->GetFormat());
	m_dropDownExample->addDropDownOption(L"500x100", m_dropDownBodyFormat->GetFormat());
	m_dropDownExample->addDropDownOption(L"I can be whatever you want me to be", m_dropDownBodyFormat->GetFormat());

	// Create basic text object
	m_textX = std::unique_ptr<Text>(new Text(D2D1::RectF(100.0f, 175.0f, 300.0f, 225.0f), m_buttonTextFormat->GetFormat(), L""));
	m_textY = std::unique_ptr<Text>(new Text(D2D1::RectF(350.0f, 175.0f, 550.0f, 225.0f), m_buttonTextFormat->GetFormat(), L""));

	// Create and customize basic text object
	m_dogeText[0] = std::unique_ptr<Text>(new Text(D2D1::RectF(590.0f, 125.0f, 890.0f, 175.0f), m_buttonTextFormat->GetFormat(), L"such UI"));
	m_dogeText[0]->changeColor(0x33FF46, 1.0f);
	m_dogeText[1] = std::unique_ptr<Text>(new Text(D2D1::RectF(780.0f, 170.0f, 1080.0f, 220.0f), m_buttonTextFormat->GetFormat(), L"very checkbox"));
	m_dogeText[1]->changeColor(0xFF3333, 1.0f);
	m_dogeText[2] = std::unique_ptr<Text>(new Text(D2D1::RectF(650.0f, 370.0f, 950.0f, 420.0f), m_buttonTextFormat->GetFormat(), L"much slider"));
	m_dogeText[2]->changeColor(0xFFEF03, 1.0f);
	m_buttonTextFormat->changeFontSize(15.0f);
	m_dogeText[3] = std::unique_ptr<Text>(new Text(D2D1::RectF(600.0f, 320.0f, 900.0f, 370.0f), m_buttonTextFormat->GetFormat(), L"many button"));
	m_dogeText[3]->changeColor(0x336BFF, 1.0f);
	m_buttonTextFormat->changeFontSize(25.0f);
	m_dogeText[4] = std::unique_ptr<Text>(new Text(D2D1::RectF(700.0f, 300.0f, 1100.0f, 350.0f), m_buttonTextFormat->GetFormat(), L"wow"));
}

void StartUIState::update(double dt)
{
	m_textX->changeText(std::to_wstring(IO::get()->getMouseCoordinates().x));
	m_textY->changeText(std::to_wstring(IO::get()->getMouseCoordinates().y));

	if (m_backButton->checkMouseClick())
	{
		// Button was clicked!
		// Do an event here (in this case pop)
		pop_one(false);
	}

	if (m_sliderExample->checkMouseHold()) 
	{
		// Player released the slider and made a decision
		// fetch slider value and send event
		// m_sliderExample->getSliderValue();
	}

	if (m_dropDownExample->checkMouseClick())
	{
		// Player clicked on one of the drop down options
		// Fetch current selected values and send event
	}

	if (m_checkbox1->checkIfMouseChecked()) 
	{
		// Player checked the checkbox!
		// What happens now?
	}

	if (m_checkbox1->checkIfMouseUnchecked()) 
	{
		// Player unchecked the checkbox!
		// What happens now?
	}

	if (m_checkbox2->checkIfMouseChecked()) 
	{
		// Player checked the checkbox!
		// What happens now?
	}

	if (m_checkbox2->checkIfMouseUnchecked()) 
	{
		// Player unchecked the checkbox!
		// What happens now?
	}

}

void StartUIState::draw()
{
}

void StartUIState::drawUI()
{
	// All UI drawcalls have to happen inbetween BeginDraw() and EndDraw()
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_backButton->render();
	m_doge->render();
	m_checkbox1->render();
	m_checkbox2->render();
	m_sliderExample->render();
	m_dropDownExample->render();
	m_textX->render();
	m_textY->render();
	m_textY->renderGridSystem();

	for (int i = 0; i < 5; i++)
		m_dogeText[i]->render();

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
