#include "pch.h"
#include "ControlsUIState.h"
#include "Controls.h"
#include "Network.h"
#include "Localization.h"

ControlsUIState::ControlsUIState() : StateItem("ControlsUIState")
{
	std::wstring instructions = Localization::getWString(L"ui.controls.instructions");
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	// At the moment there is no easy way to translate enum to string, so currently we do not fetch the data from controller.
	// Even if manually matched the current controlers to string, we would still have the problem later if we where to do keybinds, as there is alot of keys which would have to be manually matched.
	// So for the MVP, we just have a string here.

	m_actionsString = Localization::getWString(L"ui.controls.actions");

	m_keyboardControls = L"[W][A][S][D]\n"
		L"[Space]\n"
		L"[MMB] / [E]\n"
		L"[LMB]\n"
		L"[F] / [Scroll]\n"
		L"[F1]\n"
		L"[Q]\n"
		L"[Esc]\n"
		L"[Tab]\n";

	m_xboxController = L"[Left Stick]\n"
		L"[A]\n"
		L"[LB]\n"
		L"[RT]\n"
		L"[Y]\n"
		L"[D-Down]\n"
		L"[RS]\n"
		L"[START]\n"
		L"[D-Up]\n";

	m_playstationController = L"[Left Stick]\n"
		L"[X]\n"
		L"[L1]\n"
		L"[L2]\n"
		L"[R2]\n"
		L"[R3]\n"
		L"[SQUARE]\n"
		L"[OPTIONS]\n"
		L"[TRIANGLE]\n";

	m_nintendoController = L"[Left Stick]\n"
		L"[B]\n"
		L"[L]\n"
		L"[ZL]\n"
		L"[ZR]\n"
		L"[RS]\n"
		L"[Y]\n"
		L"[PLUS]\n"
		L"[X]\n";

	// UI
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	m_howToPlayTitle = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.2f), float2(300.0f, 30.0f), HorAlign::Center, VerAlign::Center), titleTextFormat, Localization::getWString(L"ui.controls.how_to_play"));
	m_controlsTitle = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.65f, screenSize.y * 0.4f), float2(300.0f, 30.0f), HorAlign::Center, VerAlign::Center), titleTextFormat, Localization::getWString(L"ui.controls.controls"));
	m_iconsTitle = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.45f, screenSize.y * 0.4f), float2(300.0f, 30.0f), HorAlign::Center, VerAlign::Center), titleTextFormat, Localization::getWString(L"ui.controls.scanner_icons"));

	std::shared_ptr<TextFormat> dropDowTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 16.0f);
	dropDowTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_presetSelector = std::make_unique<DropDownSelection>(UIPosition(float2(screenSize.x * 0.65f, screenSize.y * 0.5f), float2(200.0f, 30.0f), HorAlign::Center, VerAlign::Center), titleTextFormat, dropDowTextFormat, L"", Localization::getWString(L"ui.controls.keyboard"), 175.0f);
	m_presetSelector->addDropDownOption(Localization::getWString(L"ui.controls.xbox_controller"), dropDowTextFormat);
	m_presetSelector->addDropDownOption(Localization::getWString(L"ui.controls.playstation_controller"), dropDowTextFormat);
	m_presetSelector->addDropDownOption(Localization::getWString(L"ui.controls.nintendo_controller"), dropDowTextFormat);

	m_presetSelector->changeOptionColor(Color(0x0eaf9b, 1), Color(0x0b8a8f, 1), Color(0x0b8a8f, 1));
	m_presetSelector->changeSelectedColor(Color(0x0eaf9b, 1), Color(0x0b8a8f, 1), Color(0x0b8a8f, 1));

	std::shared_ptr<TextFormat> mainTextFormatLeading = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);
	std::shared_ptr<TextFormat> controllerTextFormatLeading = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);
	std::shared_ptr<TextFormat> controllerTextFormatTrailing = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);

	mainTextFormatLeading->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	mainTextFormatLeading->setFontWeight(DWRITE_FONT_WEIGHT_MEDIUM);
	controllerTextFormatTrailing->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	controllerTextFormatTrailing->setFontWeight(DWRITE_FONT_WEIGHT_MEDIUM);
	controllerTextFormatLeading->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	controllerTextFormatLeading->setFontWeight(DWRITE_FONT_WEIGHT_MEDIUM);

	m_howToPlay = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.45f, screenSize.y * 0.5f), float2(450.0f, 500.0f), HorAlign::Center, VerAlign::Center), mainTextFormatLeading, instructions);
	m_controls = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.45f, screenSize.y * 0.6f), float2(100.0f, 500.0f), HorAlign::Center, VerAlign::Center), controllerTextFormatLeading, m_keyboardControls);
	m_actions = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.45f, screenSize.y * 0.7f), float2(160.0f, 500.0f), HorAlign::Center, VerAlign::Center), controllerTextFormatTrailing, m_actionsString);

	m_deposit = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.65f, screenSize.y * 0.6f), float2(140.0f, 50.0f), HorAlign::Center, VerAlign::Center), controllerTextFormatLeading, Localization::getWString(L"ui.controls.deposit_station"));
	m_hotspot = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.65f, screenSize.y * 0.7f), float2(140.0f, 50.0f), HorAlign::Center, VerAlign::Center), controllerTextFormatLeading, Localization::getWString(L"ui.controls.mineral_hotspot"));
	m_deposit->setTranslation(20, 20);
	m_hotspot->setTranslation(20, 20);
  
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	m_backButton = std::make_unique<Button>(UIPosition(float2(50.0f, screenSize.y - 50.0f), float2(150.0f, 45.0f), HorAlign::Left, VerAlign::Bottom), buttonTextFormat, Localization::getWString(L"ui.common.back"), 10.0f);
	m_tutorialButton = std::make_unique<Button>(UIPosition(float2(screenSize.x - 50.0f, screenSize.y - 50.0f), float2(250.0f, 45.0f), HorAlign::Right, VerAlign::Bottom), buttonTextFormat, Localization::getWString(L"ui.tutorial.play_tutorial"), 10.0f);

	m_backgroundBoxInfo = std::make_unique<PlainSquare>(UIPosition(float2(screenSize.x * 0.45f, screenSize.y * 0.5f), float2(500.0f, 600.0f), HorAlign::Center, VerAlign::Center));
	m_backgroundBoxInfo->setColor(0x374e4a);
	m_backgroundBoxInfo->setOutlineRender(true, false, false);
	m_backgroundBoxInfo->setOutlineColor(Color(0x7f708a, 1.0f));
	m_backgroundBoxInfo->setOutlineSize(4.0f);
	m_backgroundBoxInfo->setOpacity(0.85f);

	m_backgroundBoxControls = std::make_unique<PlainSquare>(UIPosition(float2(screenSize.x * 0.45f, screenSize.y * 0.5f), float2(300.0f, 360.0f), HorAlign::Center, VerAlign::Center));
	m_backgroundBoxControls->setColor(0x374e4a);
	m_backgroundBoxControls->setOutlineRender(true, false, false);
	m_backgroundBoxControls->setOutlineColor(Color(0x7f708a, 1.0f));
	m_backgroundBoxControls->setOutlineSize(4.0f);
	m_backgroundBoxControls->setOpacity(0.85f);

	m_backgroundBoxIcons = std::make_unique<PlainSquare>(UIPosition(float2(screenSize.x * 0.45f, screenSize.y * 0.5f), float2(300.0f, 220.0f), HorAlign::Center, VerAlign::Center));
	m_backgroundBoxIcons->setTranslation(0, -1);
	m_backgroundBoxIcons->setColor(0x374e4a);
	m_backgroundBoxIcons->setOutlineRender(true, false, false);
	m_backgroundBoxIcons->setOutlineColor(Color(0x7f708a, 1.0f));
	m_backgroundBoxIcons->setOutlineSize(4.0f);
	m_backgroundBoxIcons->setOpacity(0.85f);
	

	m_info1 = std::make_shared<Image>(UIPosition(float2(screenSize.x * 0.75f, screenSize.y * 0.7f), float2(50.0f, 50.0f), HorAlign::Center, VerAlign::Center), L"depositIcon.png");
	m_info1->setTranslation(-15, 10);
	m_info2 = std::make_shared<Image>(UIPosition(float2(screenSize.x * 0.75f, screenSize.y * 0.8f), float2(50.0f, 50.0f), HorAlign::Center, VerAlign::Center), L"Mineral.png");
	m_info2->setTranslation(-15, 10);
}

void ControlsUIState::init()
{
}

void ControlsUIState::destruct()
{
}

void ControlsUIState::update(double dt)
{
	if (Controls::controlDown(Controls::BACK))
		m_backButton->setGamepadDown(true);
	CommonMenuFoundation::update(dt);
	if (m_backButton->checkMouseClick()
		|| Controls::controlReleased(Controls::BACK))
	{
		m_backButton->setGamepadDown(false);
		pop_one(false);
	}

	m_tutorialButton->setVisibility(!Network::getInstance()->getLobbyManager().isConnectedToMatchLobby());
	if (m_tutorialButton->checkMouseClick())
		Network::getInstance()->getLobbyManager().createLobby_Tutorial();

	if (m_presetSelector->checkMouseClick())
	{
		if (m_presetSelector->getSelectedTextOption() == Localization::getWString(L"ui.controls.keyboard"))
		{
			m_controls->setText(m_keyboardControls);
		}
		else if (m_presetSelector->getSelectedTextOption() == Localization::getWString(L"ui.controls.xbox_controller"))
		{
			m_controls->setText(m_xboxController);
		}
		else if (m_presetSelector->getSelectedTextOption() == Localization::getWString(L"ui.controls.playstation_controller"))
		{
			m_controls->setText(m_playstationController);
		}
		else if (m_presetSelector->getSelectedTextOption() == Localization::getWString(L"ui.controls.nintendo_controller"))
		{
			m_controls->setText(m_nintendoController);
		}
	}
}

void ControlsUIState::draw()
{
}

void ControlsUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	m_backgroundBoxInfo->render();
	m_backgroundBoxControls->render();
	m_backgroundBoxIcons->render();

	m_howToPlayTitle->render();
	m_controlsTitle->render();
	m_iconsTitle->render();
	m_howToPlay->render();
	m_backButton->render();
	m_tutorialButton->render();
	m_controls->render();
	m_actions->render();
	m_deposit->render();
	m_hotspot->render();
	m_info1->render();
	m_info2->render();

	m_presetSelector->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void ControlsUIState::play()
{
	//Change deafult to Xbox controller if using gamepad
	if (Controls::usingGamePad())
	{
		m_presetSelector->setSelectedOption(Localization::getWString(L"ui.controls.xbox_controller"));
		m_controls->setText(m_xboxController);
	}
}

void ControlsUIState::pause()
{
}

void ControlsUIState::restart()
{
}
