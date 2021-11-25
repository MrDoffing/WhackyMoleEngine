#include "pch.h"
#include "ControlsUIState.h"
#include "Controls.h"
#include "Client.h"

ControlsUIState::ControlsUIState() : StateItem("ControlsUIState")
{
	std::wstring instructions = L"Use your tools to collect minerals and become the number one mole digger.\n\n"
		L"To navigate the caves easier, your contractor has provided you with a grappling hook and a terrain scanner, as they strongly believe in efficiency.\n\n"
		L"To keep your minerals safe, store them in one of the various carts placed out on the map. The other moles have short arms and will not be able to reach inside it.\n\n"
		L"If you encounter another mole, try to take them out with your bombs to make them drop their minerals. You can also use your pickaxe up close.\n\n"
		L"Keep a lookout for powerups. They can be found scattered across the level and conatins some very usefull upgrades.\n\n"
		L"First mole to deposit enough minerals or the one with highest mineral count when the time runs out wins!\n";

	// At the moment there is no easy way to translate enum to string, so currently we do not fetch the data from controller.
	// Even if manually matched the current controlers to string, we would still have the problem later if we where to do keybinds, as there is alot of keys which would have to be manually matched.
	// So for the MVP, we just have a string here.

	m_actionsString = L"Move:\n"
		L"Jump:\n"
		L"Grapple:\n"
		L"Throw bomb:\n"
		L"Dig:\n"
		L"Scan:\n"
		L"Interact:\n"
		L"Pause:\n"
		L"Scoreboard:\n";

	m_keyboardControls = L"[W][A][S][D]\n"
		L"[Space]\n"
		L"[MMB] / [E]\n"
		L"[RMB]\n"
		L"[LMB]\n"
		L"[Q]\n"
		L"[F]\n"
		L"[Esc]\n"
		L"[Tab]\n";

	m_controllerPreset1 = L"[Left Stick]\n"
		L"[A]\n"
		L"[LB]\n"
		L"[LT]\n"
		L"[RT]\n"
		L"[RS]\n"
		L"[X]\n"
		L"[START]\n"
		L"[Y]\n";

	m_controllerPreset2 = L"[Left Stick]\n"
		L"[A]\n"
		L"[LT]\n"
		L"[RB]\n"
		L"[RT]\n"
		L"[RS]\n"
		L"[X]\n"
		L"[START]\n"
		L"[Y]\n";

	m_controllerPreset3 = L"[Left Stick]\n"
		L"[A]\n"
		L"[LT]\n"
		L"[RB]\n"
		L"[RT]\n"
		L"[LB]\n"
		L"[X]\n"
		L"[START]\n"
		L"[Select]\n";

	// UI
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_howToPlayTitle = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::YMIN, 300.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"How to play");
	m_controlsTitle = std::make_unique<Text>(GridPosition(GRID_X::X19, GRID_Y::YMIN, 300.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Controls");

	std::shared_ptr<TextFormat> dropDowTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 16.0f);
	m_presetSelector = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X19, GRID_Y::Y12, 200.0f, 30.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDowTextFormat, L"", L"Keyboard", 175.0f);
	m_presetSelector->addDropDownOption(L"Controller Preset 1", dropDowTextFormat);
	m_presetSelector->addDropDownOption(L"Controller Preset 2", dropDowTextFormat);
	m_presetSelector->addDropDownOption(L"Controller Preset 3", dropDowTextFormat);

	std::shared_ptr<TextFormat> mainTextFormatLeading = std::make_shared<TextFormat>(L"sofija.regular", 18.0f);
	std::shared_ptr<TextFormat> controllerTextFormatLeading = std::make_shared<TextFormat>(L"sofija.regular", 18.0f);
	std::shared_ptr<TextFormat> controllerTextFormatTrailing = std::make_shared<TextFormat>(L"sofija.regular", 18.0f);

	mainTextFormatLeading->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	mainTextFormatLeading->setFontWeight(DWRITE_FONT_WEIGHT_MEDIUM);
	controllerTextFormatTrailing->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	controllerTextFormatTrailing->setFontWeight(DWRITE_FONT_WEIGHT_MEDIUM);
	controllerTextFormatLeading->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	controllerTextFormatLeading->setFontWeight(DWRITE_FONT_WEIGHT_MEDIUM);

	m_howToPlay = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::Y12, 450.0f, 500.0f, GRID_POSITION_TYPE::CENTER), mainTextFormatLeading, instructions);
	m_controls = std::make_unique<Text>(GridPosition(GRID_X::XMAX, GRID_Y::Y12, 100.0f, 500.0f, GRID_POSITION_TYPE::CENTER), controllerTextFormatLeading, m_keyboardControls);
	m_actions = std::make_unique<Text>(GridPosition(GRID_X::X15, GRID_Y::Y12, 160.0f, 500.0f, GRID_POSITION_TYPE::CENTER), controllerTextFormatTrailing, m_actionsString);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"BACK", 10.0f);

	m_backgroundBoxInfo = std::make_unique<PlainSquare>(GridPosition(GRID_X::X1, GRID_Y::Y11, 500.0f, 600.0f, GRID_POSITION_TYPE::CENTER));
	m_backgroundBoxInfo->setColor(0x374e4a);
	m_backgroundBoxInfo->setOutlineRender(true, false, false);
	m_backgroundBoxInfo->setOutlineColor(Color(0x7f708a, 1.0f));
	m_backgroundBoxInfo->setOutlineSize(4.0f);
	m_backgroundBoxInfo->setOpacity(0.85f);

	m_backgroundBoxControls = std::make_unique<PlainSquare>(GridPosition(GRID_X::X19, GRID_Y::Y6, 280.0f, 360.0f, GRID_POSITION_TYPE::CENTER));
	//m_backgroundBoxControls->setTranslation(0, -5);
	m_backgroundBoxControls->setColor(0x374e4a);
	m_backgroundBoxControls->setOutlineRender(true, false, false);
	m_backgroundBoxControls->setOutlineColor(Color(0x7f708a, 1.0f));
	m_backgroundBoxControls->setOutlineSize(4.0f);
	m_backgroundBoxControls->setOpacity(0.85f);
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
			m_controls->setText(m_keyboardControls);
		}
		else if (m_presetSelector->getSelectedTextOption() == L"Controller Preset 1")
		{
			m_controls->setText(m_controllerPreset1);
			Controls::setPreset(1);
		}
		else if (m_presetSelector->getSelectedTextOption() == L"Controller Preset 2")
		{
			m_controls->setText(m_controllerPreset2);
			Controls::setPreset(2);
		}
		else if (m_presetSelector->getSelectedTextOption() == L"Controller Preset 3")
		{
			m_controls->setText(m_controllerPreset3);
			Controls::setPreset(3);
		}
	}

	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GamePadButton::B))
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

	m_backgroundBoxInfo->render();
	m_backgroundBoxControls->render();

	m_howToPlayTitle->render();
	m_controlsTitle->render();
	m_howToPlay->render();
	m_backButton->render();
	m_controls->render();
	m_actions->render();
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
