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
	//m_doge = std::unique_ptr<Image>(new Image(GridPosition(300.0f, GRID_X::X14, GRID_Y::Y3, 300.0f), L"Doge.png"));
	// 
	//Top left
	//m_test1 = std::unique_ptr<Image>(new Image(GridPosition(GRID_X::X1, 300.0f, GRID_Y::Y1, 300.0f), L"Doge.png"));
	m_test1 = std::unique_ptr<Button>(new Button(GridPosition(GRID_X::X1, 300.0f, GRID_Y::Y1, 50.0f), m_buttonTextFormat->GetFormat(), L"TOP LEFT"));
	//Top right
	//m_test2 = std::unique_ptr<Image>(new Image(GridPosition(300.0f, GRID_X::X20, GRID_Y::Y1, 300.0f), L"Doge.png"));
	m_test2 = std::unique_ptr<Button>(new Button(GridPosition(300.0f, GRID_X::X20, GRID_Y::Y1, 50.0f), m_buttonTextFormat->GetFormat(), L"TOP RIGHT"));
	//Bottom left
	//m_test3 = std::unique_ptr<Image>(new Image(GridPosition(GRID_X::X1, 300.0f, 300.0f, GRID_Y::Y20), L"Doge.png"));
	m_test3 = std::unique_ptr<Button>(new Button(GridPosition(GRID_X::X1, 300.0f, 50.0f, GRID_Y::Y20), m_buttonTextFormat->GetFormat(), L"BOTTOM LEFT"));
	//Bottom right
	//m_test4 = std::unique_ptr<Image>(new Image(GridPosition(300.0f, GRID_X::X20, 300.0f, GRID_Y::Y20), L"Doge.png"));
	m_test4 = std::unique_ptr<Button>(new Button(GridPosition(300.0f, GRID_X::X20, 50.0f, GRID_Y::Y20), m_buttonTextFormat->GetFormat(), L"BOTTOM RIGHT"));

	// Create button
	//m_backButton = std::unique_ptr<Button>(new Button(GridPosition(GRID_X::X1, 150.0f, 50.0f, GRID_Y::Y20), m_buttonTextFormat->GetFormat(), L"BACK", 10.0f));

	// Create checkbox
	//m_checkbox1 = std::unique_ptr<Checkbox>(new Checkbox(GridPosition(GRID_X::X3, 25.0f, GRID_Y::Y3, 25.0f), m_titleTextFormat->GetFormat(), L"Checkbox 1", 150.0f));
	//m_checkbox2 = std::unique_ptr<Checkbox>(new Checkbox(GridPosition(GRID_X::X3, 25.0f, GRID_Y::Y5, 25.0f), m_titleTextFormat->GetFormat(), L"Checkbox 2", 150.0f));

	// Create slider
	m_sliderExample = std::unique_ptr<Slider>(new Slider(GridPosition(300.0f, GRID_X::X20, 25.0f, GRID_Y::Y20), m_titleTextFormat->GetFormat(), m_textBodyFormat->GetFormat(), L"Scale UI", 50.0f, 200.0f, 150.0f));
	
	// Create dropDown
	//m_dropDownExample = std::unique_ptr<DropDownSelection>(new DropDownSelection(GridPosition(300.0f, GRID_X::X20, GRID_Y::Y1, 30.0f), m_titleTextFormat->GetFormat(), m_dropDownBodyFormat->GetFormat(), L"DROP DOWN", L"100x200", 150.0f));
	//m_dropDownExample->addDropDownOption(L"Hello there", m_dropDownBodyFormat->GetFormat());
	//m_dropDownExample->addDropDownOption(L"300x600", m_dropDownBodyFormat->GetFormat());
	//m_dropDownExample->addDropDownOption(L"Look at me, I am an option", m_dropDownBodyFormat->GetFormat());
	//m_dropDownExample->addDropDownOption(L"500x100", m_dropDownBodyFormat->GetFormat());
	//m_dropDownExample->addDropDownOption(L"I can be whatever you want me to be", m_dropDownBodyFormat->GetFormat());

	// Create basic text object
	m_textX = std::unique_ptr<Text>(new Text(GridPosition(GRID_X::X1, 100.0f, GRID_Y::Y1, 50.0f), m_buttonTextFormat->GetFormat(), L""));
	m_textY = std::unique_ptr<Text>(new Text(GridPosition(GRID_X::X3, 100.0f, GRID_Y::Y1, 50.0f), m_buttonTextFormat->GetFormat(), L""));
}

void StartUIState::update(double dt)
{
	m_textX->changeText(std::to_wstring(IO::get()->getMouseCoordinates().x));
	m_textY->changeText(std::to_wstring(IO::get()->getMouseCoordinates().y));

	//if (m_backButton->checkMouseClick())
	//{
	//	// Button was clicked!
	//	// Do an event here (in this case pop)
	//	pop_one(false);
	//}

	if (m_sliderExample->checkMouseHold()) 
	{
		// Player released the slider and made a decision
		// fetch slider value and send event
		DelegateUIScaleEvent event;
		event.percentage = ((float)m_sliderExample->getSliderValue()/100.0f);
		event.dispatch();
	}

	if (m_test1->checkMouseClick())
	{
	}
	if (m_test2->checkMouseClick())
	{
	}
	if (m_test3->checkMouseClick())
	{
	}
	if (m_test4->checkMouseClick())
	{
	}

	//if (m_dropDownExample->checkMouseClick())
	//{
	//	// Player clicked on one of the drop down options
	//	// Fetch current selected values and send event
	//}

	//if (m_checkbox1->checkIfMouseChecked()) 
	//{
	//	// Player checked the checkbox!
	//	// What happens now?
	//}

	//if (m_checkbox1->checkIfMouseUnchecked()) 
	//{
	//	// Player unchecked the checkbox!
	//	// What happens now?
	//}

	//if (m_checkbox2->checkIfMouseChecked()) 
	//{
	//	// Player checked the checkbox!
	//	// What happens now?
	//}

	//if (m_checkbox2->checkIfMouseUnchecked()) 
	//{
	//	// Player unchecked the checkbox!
	//	// What happens now?
	//}

}

void StartUIState::draw()
{
}

void StartUIState::drawUI()
{
	// All UI drawcalls have to happen inbetween BeginDraw() and EndDraw()
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	//m_doge->render();
	//m_checkbox1->render();
	//m_checkbox2->render();
	m_test1->render();
	m_test2->render();
	m_test3->render();
	m_test4->render();
	//m_backButton->render();
	m_sliderExample->render();
	//m_dropDownExample->render();
	//m_textX->render();
	//m_textY->render();
	m_textY->renderGridSystem();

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
