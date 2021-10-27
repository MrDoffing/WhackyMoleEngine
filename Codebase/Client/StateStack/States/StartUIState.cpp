#include "pch.h"
#include "StartUIState.h"
#include "IOHandler.h"
#include "States.h"
#include "Client.h"

StartUIState::StartUIState() : StateItem("StartUIState")
{
	//m_topLeft = std::make_unique<Image>(GridPosition(GRID_X::X1, GRID_Y::Y1, 100.0f, 100.0f, GRID_POSITION_TYPE::TOP_LEFT), L"Doge.png");
	//m_top = std::make_unique<Image>(GridPosition(GRID_X::X1, GRID_Y::Y1, 100.0f, 100.0f, GRID_POSITION_TYPE::TOP), L"Doge.png");
	//m_topRight = std::make_unique<Image>(GridPosition(GRID_X::X1, GRID_Y::Y1, 100.0f, 100.0f, GRID_POSITION_TYPE::TOP_RIGHT), L"Doge.png");
	//m_center = std::make_unique<Image>(GridPosition(GRID_X::X1, GRID_Y::Y1, 100.0f, 100.0f, GRID_POSITION_TYPE::CENTER), L"Doge.png");
	//m_bottomLeft = std::make_unique<Image>(GridPosition(GRID_X::X1, GRID_Y::Y1, 100.0f, 100.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), L"Doge.png");
	//m_bottom = std::make_unique<Image>(GridPosition(GRID_X::X1, GRID_Y::Y1, 100.0f, 100.0f, GRID_POSITION_TYPE::BOTTOM), L"Doge.png");
	//m_bottomRight = std::make_unique<Image>(GridPosition(GRID_X::X1, GRID_Y::Y1, 100.0f, 100.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), L"Doge.png");
}

void StartUIState::init()
{
	// All UI has to be constructed, this is an example for how they all get created.
	// They can all still be fully customized afterwards using their own functions.

	//// Create the most common formats we will use
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	titleTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	std::shared_ptr<TextFormat> textBodyFormat = std::make_shared<TextFormat>(L"Blogger Sans", 16.0f);
	textBodyFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	std::shared_ptr<TextFormat> dropDownBodyFormat = std::make_shared<TextFormat>(L"Blogger Sans", 18.0f);
	dropDownBodyFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);




	// Create checkbox
	m_checkbox1 = std::make_unique<Checkbox>(GridPosition(GRID_X::X10, GRID_Y::Y1, 25.0f, 25.0f, GRID_POSITION_TYPE::TOP), titleTextFormat, L"Checkbox 1", 150.0f);
	m_checkbox2 = std::make_unique<Checkbox>(GridPosition(GRID_X::X10, GRID_Y::Y4, 25.0f, 25.0f, GRID_POSITION_TYPE::BOTTOM), titleTextFormat, L"Checkbox 2", 150.0f);

	// Create image
	m_doge = std::make_unique<Image>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 300.0f, GRID_POSITION_TYPE::CENTER), L"Doge.png");

	// Create button
	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonTextFormat, L"BACK", 10.0f);
	m_playButton = std::make_unique<Button>(GridPosition(GRID_X::X1, GRID_Y::Y4, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonTextFormat, L"PLAY", 10.0f);

	// Create slider
	m_sliderExample = std::make_unique<Slider>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 25.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), titleTextFormat, textBodyFormat, L"Scale UI", 50.0f, 200.0f, 100.0f, 150.0f);
	
	// Create dropDown
	m_dropDownExample = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 30.0f, GRID_POSITION_TYPE::TOP_RIGHT), titleTextFormat, dropDownBodyFormat, L"DROP DOWN", L"100x200", 150.0f);
	m_dropDownExample->addDropDownOption(L"Hello there", dropDownBodyFormat);
	m_dropDownExample->addDropDownOption(L"300x600", dropDownBodyFormat);
	m_dropDownExample->addDropDownOption(L"Look at me, I am an option", dropDownBodyFormat);
	m_dropDownExample->addDropDownOption(L"500x100", dropDownBodyFormat);
	m_dropDownExample->addDropDownOption(L"I can be whatever you want me to be", dropDownBodyFormat);

	 //Create basic text object
	m_textX = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::Y1, 100.0f, 50.0f, GRID_POSITION_TYPE::TOP_LEFT), buttonTextFormat, L"");
	m_textY = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::Y3, 100.0f, 50.0f, GRID_POSITION_TYPE::TOP_LEFT), buttonTextFormat, L"");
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
	
	if (m_playButton->checkMouseClick())
	{
		// Button was clicked!
		// Do an event here
		Client::getInstance()->setConnectTo(Client::ConnectTo::Server);
		push<ConnectingUIState>();
	}

	if (m_sliderExample->checkMouseHold()) 
	{
		// Player released the slider and made a decision
		// fetch slider value and send event
		DelegateUIScaleEvent event;
		event.percentage = ((float)m_sliderExample->getSliderValue()/100.0f);
		event.dispatch();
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

	//m_topLeft->render();
	//m_top->render();
	//m_topRight->render();
	//m_center->render();
	//m_bottomLeft->render();
	//m_bottom->render();
	//m_bottomRight->render();

	m_doge->render();
	m_checkbox1->render();
	m_checkbox2->render();
	m_backButton->render();
	m_playButton->render();
	m_sliderExample->render();
	m_dropDownExample->render();
	m_textX->render();
	m_textY->render();
	m_textX->renderTextBox();
	m_textY->renderTextBox();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void StartUIState::play()
{
	Client::getInstance()->setNetworkActive(false);
}

void StartUIState::pause()
{
}

void StartUIState::restart()
{
}
