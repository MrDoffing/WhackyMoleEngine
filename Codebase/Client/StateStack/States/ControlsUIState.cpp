#include "pch.h"
#include "ControlsUIState.h"
#include "Controls.h"
#include "Client.h"

ControlsUIState::ControlsUIState() : StateItem("ControlsUIState")
{
	std::wstring instructions = L"1. Use your bombs or pickaxe to collect the most minerals and become the number one mole digger! Minerals can exist both inside the caves and in the terrain.\n\n"
		L"2. To navigate the caves easier, your contractor has provided you with a grappling hook and a terrain scanner, as they strongly believe in efficiency.\n\n"
		L"3. But watch out! You are not the only hired mole digger in the cave, be careful so they do not steal your minerals.\n\n"
		L"4. To keep your minerals safe, store them in one of the various carts placed out on the map. The other moles have short arms and will not be able to reach inside it.\n\n"
		L"5. If you encounter another mole, try to scare them with your bombs to make them drop their minerals. If a mole is too close you can also use your pickaxe.\n\n"
		L"6. Let the best mineral collector win!\n";

	// At the moment there is no easy way to translate enum to string, so currently we do not fetch the data from controller.
	// Even if manually matched the current controlers to string, we would still have the problem later if we where to do keybinds, as there is alot of keys which would have to be manually matched.
	// So for the MVP, we just have a string here.
	m_keyboardControls = L"Forward: [W]\n\n"
		L"Backward: [S]\n\n"
		L"Left: [A]\n\n"
		L"Right: [D]\n\n"
		L"Jump: [Space]\n\n"
		L"Grapple: [Middle Mouse Button] or [E]\n\n"
		L"Throw bomb: [Right Mouse Button]\n\n"
		L"Dig: [Left Mouse Button]\n\n"
		L"Scan: [Q]\n\n"
		L"Interact: [F]\n\n"
		L"Pause: [Esc]\n\n"
		L"Scoreboard: [Tab]\n\n";

	m_controllerPreset1 = L"Jump: [A]\n\n"
		L"Grapple: [LB]\n\n"
		L"Throw bomb: [LT]\n\n"
		L"Dig: [RT]\n\n"
		L"Scan: [RS]\n\n"
		L"Interact: [X]\n\n"
		L"Scoreboard [Y]\n\n";

	m_controllerPreset2 = L"Jump: [A]\n\n"
		L"Grapple: [LT]\n\n"
		L"Throw bomb: [RB]\n\n"
		L"Dig: [RT]\n\n"
		L"Scan: [RS]\n\n"
		L"Interact: [X]\n\n"
		L"Scoreboard [Y]\n\n";

	m_controllerPreset3 = L"Jump: [A]\n\n"
		L"Grapple: [LT]\n\n"
		L"Throw bomb: [RB]\n\n"
		L"Dig: [RT]\n\n"
		L"Scan: [LB]\n\n"
		L"Interact: [X]\n\n"
		L"Scoreboard [Select]\n\n";

	// UI
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_howToPlayTitle = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::Y1, 300.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"How to play");
	m_controlsTitle = std::make_unique<Text>(GridPosition(GRID_X::X18, GRID_Y::Y1, 300.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Controls");

	std::shared_ptr<TextFormat> dropDowTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 16.0f);
	m_presetSelector = std::make_unique<DropDownSelection>(GridPosition(GRID_X::XMAX, GRID_Y::Y1, 200.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDowTextFormat, L"Controls", L"Keyboard", 150.0f);
	m_presetSelector->addDropDownOption(L"Controller Preset 1", dropDowTextFormat);
	m_presetSelector->addDropDownOption(L"Controller Preset 2", dropDowTextFormat);
	m_presetSelector->addDropDownOption(L"Controller Preset 3", dropDowTextFormat);

	std::shared_ptr<TextFormat> mainTextFormat = std::make_shared<TextFormat>(L"Blogger Sans", 16.0f);
	mainTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_howToPlay = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::Y13, 350.0f, 500.0f, GRID_POSITION_TYPE::CENTER), mainTextFormat, instructions);
	m_controls = std::make_unique<Text>(GridPosition(GRID_X::X18, GRID_Y::Y13, 250.0f, 500.0f, GRID_POSITION_TYPE::CENTER), mainTextFormat, m_keyboardControls);

	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y1, 150.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM), buttonTextFormat, L"BACK", 10.0f);
}

void ControlsUIState::init()
{
}

void ControlsUIState::update(double dt)
{
	m_background->setAbsolutePosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);

	if (Client::getInstance()->m_matchStarted && Client::getInstance()->m_gameTimeLimit <= 1.0f)
	{
		pop_one(false);
	}

	if (m_presetSelector->checkMouseClick())
	{
		if (m_presetSelector->getSelectedTextOption() == L"Keyboard")
		{
			m_controls->changeText(m_keyboardControls);
		}
		else if (m_presetSelector->getSelectedTextOption() == L"Controller Preset 1")
		{
			m_controls->changeText(m_controllerPreset1);
			Controls::setPreset(1);
		}
		else if (m_presetSelector->getSelectedTextOption() == L"Controller Preset 2")
		{
			m_controls->changeText(m_controllerPreset2);
			Controls::setPreset(2);
		}
		else if (m_presetSelector->getSelectedTextOption() == L"Controller Preset 3")
		{
			m_controls->changeText(m_controllerPreset3);
			Controls::setPreset(3);
		}
	}

	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GP::B))
	{
		pop_one(false);
	}
}

void ControlsUIState::draw()
{
}

void ControlsUIState::drawUI()
{
	Graphics::getInstance()->get2DdeviceContext()->BeginDraw();
	m_background->render();

	m_howToPlayTitle->render();
	//m_controlsTitle->render();
	m_howToPlay->render();
	m_backButton->render();
	m_controls->render();
	m_presetSelector->render();

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}
	Graphics::getInstance()->get2DdeviceContext()->EndDraw();
}

void ControlsUIState::play()
{
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
}

void ControlsUIState::pause()
{
	m_background.reset();
}

void ControlsUIState::restart()
{
}
