#include "pch.h"
#include "QuickplayUIState.h"
#include "States.h"
#include "Network.h"
#include "Localization.h"

std::string QuickplayUIState::toReadableTime(int seconds)
{
	int hours = seconds / 3600;
	int minutes = (seconds % 3600) / 60;
	int secs = seconds % 60;
	std::string result;
	if (hours > 0)
		result += std::to_string(hours) + "h ";
	if (minutes > 0)
		result += std::to_string(minutes) + "m ";
	if (secs > 0)
		result += std::to_string(secs) + "s";
	if (result.empty())
		result = "0s";
	if (result.back() == ' ')
		result.pop_back(); // remove trailing space
	return result;
}

QuickplayUIState::QuickplayUIState() : StateItem("QuickplayUIState")
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	buttonTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	buttonTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> descriptiveTextFormat_topCenter = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>();
	m_groupMatchmakingWidget->setIsRootParent();

	m_title = std::make_shared<Text>(UIPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, Localization::getInstance().getWString(L"ui.quickplay.title"));
	m_title->setTranslation(screenSize.x / 2, 200);

	m_group = std::make_shared<UIGroup>();
	m_group->setTranslation(screenSize / 2);

	m_modeOptiongroup = std::make_shared<UIGroup>();
	m_modeOptiongroup->setTranslation(0, -100.f);
	m_group->addChild(m_modeOptiongroup);

	m_modeOption_4ffa = std::make_shared<GameModeOption>(L"listIcon.svg", 
		Localization::getInstance().getWString(L"ui.quickplay.game_modes.brawl.title"),
		Localization::getInstance().getWString(L"ui.quickplay.game_modes.brawl.description"));
	m_modeOption_8ffa = std::make_shared<GameModeOption>(L"listIcon.svg", 
		Localization::getInstance().getWString(L"ui.quickplay.game_modes.mayhem.title"),
		Localization::getInstance().getWString(L"ui.quickplay.game_modes.mayhem.description"));
	m_modeOption_2tms = std::make_shared<GameModeOption>(L"listIcon.svg", 
		Localization::getInstance().getWString(L"ui.quickplay.game_modes.armageddon.title"),
		Localization::getInstance().getWString(L"ui.quickplay.game_modes.armageddon.description"));
	m_modeOption_4tms = std::make_shared<GameModeOption>(L"listIcon.svg", 
		Localization::getInstance().getWString(L"ui.quickplay.game_modes.war.title"),
		Localization::getInstance().getWString(L"ui.quickplay.game_modes.war.description"));
	m_modeOptiongroup->addChild(m_modeOption_4ffa);
	m_modeOptiongroup->addChild(m_modeOption_8ffa);
	m_modeOptiongroup->addChild(m_modeOption_2tms);
	m_modeOptiongroup->addChild(m_modeOption_4tms);

	D2D1_RECT_F optionRect = m_modeOption_4ffa->getUIPosition().getRect();
	float2 itemSize = float2(optionRect.right - optionRect.left, optionRect.bottom - optionRect.top);
	float padding = 20.f;
	float step = itemSize.x + padding;
	float totalWidth = step * 4.f - padding;
	UIComponent* options[4] = {
		m_modeOption_4ffa.get(),
		m_modeOption_8ffa.get(),
		m_modeOption_2tms.get(),
		m_modeOption_4tms.get(),
	};
	float skewRange = 7.5f; // s: skewAmount (-s < x < s)
	float skewAccOffset = 0.f;
	for (size_t i = 0; i < ARRAYSIZE(options); i++)
	{
		float skew = Lerp<float>(-skewRange, skewRange, (float)i / (ARRAYSIZE(options) - 1));
		options[i]->setSkew(0, skew);
		float rad = skew * (DirectX::XM_PI / 180.f);
		skewAccOffset += sin(rad) * step / 2;
		options[i]->setTranslation(-totalWidth / 2.f + itemSize.x / 2.f + i * step, skewAccOffset);

		skewAccOffset += sin(rad) * step / 2;
	}


	{ // matchmake button
		float2 pos(0, 0);
		float2 size(250, 40);
		std::shared_ptr<Button> shape = std::make_shared<Button>(UIPosition(pos, size), buttonTextFormat, Localization::getInstance().getWString(L"ui.quickplay.find_match"));
		shape->setTranslation(0, 100);
		m_group->addChild(shape);
		m_button_matchmake = shape;
	}
	{ // auto requeue checkbox
		float2 pos(0, 0);
		float2 size(30, 30);
		std::shared_ptr<Checkbox> shape = std::make_shared<Checkbox>(UIPosition(pos, size, HorAlign::Left, VerAlign::Center), descriptiveTextFormat, L"");
		shape->setTranslation(125 + 20, 100);
		m_group->addChild(shape);
		m_checkbox_autoRequeue = shape;
		I_Matchmaking& matchmaker = Network::getInstance()->getLobbyManager().getMatchmaker();
		m_checkbox_autoRequeue->setCheckedStatus(m_autoRequeueToggle);
	}
	{ // auto requeue text
		float2 pos(0, 0);
		float2 size(200, 30);
		std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Left, VerAlign::Center), descriptiveTextFormat, Localization::getInstance().getWString(L"ui.quickplay.auto_requeue"));
		shape->setTranslation(125 + 20 + 30 + 20, 100);
		m_group->addChild(shape);
		m_text_autoRequeueLabel = shape;
	}
	{ // auto requeue timer text
		float2 size(400, 30);
		float2 pos(0, 220);
		std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Center, VerAlign::Top), descriptiveTextFormat_topCenter, L"-----");
		m_group->addChild(shape);
		m_text_autoRequeue = shape;
		m_text_autoRequeue->setVisibility(false);
	}

	m_searchingSection = std::make_shared<UIGroup>();
	m_searchingSection->setTranslation(0, 220);
	m_searchingSection->setVisibility(false);
	m_group->addChild(m_searchingSection);
	{ // search anim
		m_searching_animGroup = std::make_shared<UIGroup>();
		m_searchingSection->addChild(m_searching_animGroup);
		{ // animation
			float2 pos(0, 0);
			float2 size(100, 100);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size));
			m_searching_animGroup->addChild(shape);
		}
		{ // text
			float2 size(100, 30);
			float2 pos(0, 0);
			std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center), smallDescriptiveTextFormat, Localization::getInstance().getWString(L"ui.quickplay.searching"));
			shape->setColor(0x000000);
			m_searching_animGroup->addChild(shape);
			m_searching_animText = shape;
		}
	}
	{ // text
		float2 size(400, 30);
		float2 pos(0, 50 + 40);
		std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Center, VerAlign::Top), descriptiveTextFormat_topCenter, L"-----");
		m_searchingSection->addChild(shape);
		m_searching_text = shape;
	}
}

void QuickplayUIState::init()
{
}

void QuickplayUIState::destruct()
{
	I_Matchmaking& matchmaker = Network::getInstance()->getLobbyManager().getMatchmaker();
	if (matchmaker.getMatchmakingState() != MatchmakingState::Idle)
		matchmaker.stopMatchmaking();
}

void QuickplayUIState::update(float dt)
{
	CommonMenuFoundation::update(dt);
	m_groupMatchmakingWidget->update(dt);

	LobbyManager& lobbyMan = Network::getInstance()->getLobbyManager();
	I_Matchmaking& matchmaker = lobbyMan.getMatchmaker();

	// Back button
	if (m_groupMatchmakingWidget->backButtonPressed() || Controls::controlReleased(Controls::BACK)) {
		pop_one(false);
	}

	//Settings button
	if (m_groupMatchmakingWidget->settingsButtonPressed()) {
		push<SettingsUIState>();
	}

    if (Network::getInstance()->getLobbyManager().isReadyToDisplayLobby()) {
        push<LobbyV2UIState>();
    }

	const bool inMatchmaking = matchmaker.getMatchmakingState() != MatchmakingState::Idle;
	bool matchmakingStateUpdated = m_inMatchmaking != inMatchmaking;
	if (matchmakingStateUpdated) {
		m_inMatchmaking = inMatchmaking;

		m_searchingSection->setVisibility(m_inMatchmaking);
		if (m_inMatchmaking) {
			m_button_matchmake->setText(Localization::getInstance().getWString(L"ui.quickplay.stop_searching"));
			m_searchAnimtimer = 0.f; // reset anim
		}
		else {
			m_button_matchmake->setText(Localization::getInstance().getWString(L"ui.quickplay.find_match"));
		}
	}
	if (m_inMatchmaking) {
		/* TODO refactor text to use localization */
		//std::wstring text = Localization::getInstance().getWString(L"ui.quickplay.searching") + L"\n";
		//text += L"(" + Localization::getInstance().getWString(L"ui.quickplay.expected_time") + L" ";
		////int expectedQueueTime = (int)Network::getInstance()->m_matchmakingInfo.expectedQueueTime;
		//int expectedQueueTime = 0;
		//text += std::to_wstring(expectedQueueTime);
		//text += L" " + Localization::getInstance().getWString(L"ui.quickplay.seconds") + L")\n";
		////int timeInQueue = (int)Network::getInstance()->m_matchmakingInfo.timeInQueue;
		//int timeInQueue = 0;
		//text += Localization::getInstance().getWString(L"ui.quickplay.time") + L" " + std::to_wstring(timeInQueue) + L" " + Localization::getInstance().getWString(L"ui.quickplay.seconds");
		std::wstring text = matchmaker.getMatchmakingFeedback();
		text += L"\n";
		int duration = (int)floor(matchmaker.getMatchmakingDuration());
		text += L"Time in Matchmaking: " + str2wstr(toReadableTime(duration));
		m_searching_text->setText(text);
	}


	m_modeOption_4ffa->updateInteraction(dt);
	if (m_modeOption_4ffa->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) {
		if (!m_inMatchmaking)
			m_modeOption_4ffa->toggleLocked();
	}

	m_modeOption_8ffa->updateInteraction(dt);
	if (m_modeOption_8ffa->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) {
		if (!m_inMatchmaking)
			m_modeOption_8ffa->toggleLocked();
	}

	m_modeOption_2tms->updateInteraction(dt);
	if (m_modeOption_2tms->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) {
		if (!m_inMatchmaking)
			m_modeOption_2tms->toggleLocked();
	}

	m_modeOption_4tms->updateInteraction(dt);
	if (m_modeOption_4tms->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) {
		if (!m_inMatchmaking)
			m_modeOption_4tms->toggleLocked();
	}

	if (m_button_matchmake->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) {
		if (matchmaker.getMatchmakingState() == MatchmakingState::Idle) {
			const bool allGamemodesInactive = m_modeOption_4ffa->isLocked() && m_modeOption_8ffa->isLocked() && m_modeOption_2tms->isLocked() && m_modeOption_4tms->isLocked();
			if (!allGamemodesInactive) {
				MatchmakingFilterSettings filterSettings;
				filterSettings.m_gamemodeFilter.set((size_t)GameModeType::FFA4P, !m_modeOption_4ffa->isLocked());
				filterSettings.m_gamemodeFilter.set((size_t)GameModeType::FFA8P, !m_modeOption_8ffa->isLocked());
				filterSettings.m_gamemodeFilter.set((size_t)GameModeType::Teams2, !m_modeOption_2tms->isLocked());
				filterSettings.m_gamemodeFilter.set((size_t)GameModeType::Teams4, !m_modeOption_4tms->isLocked());
				matchmaker.setFilterSettings(filterSettings);
				matchmaker.startMatchmaking();
			}
			else {
				ErrorLogger::logWarning("No gamemode selected!"); // TODO hint player that no gamemode is selected
			}
		}
		else
			matchmaker.stopMatchmaking();
	}
	if (m_checkbox_autoRequeue->checkIfMouseChecked()) {
		m_autoRequeueToggle = true;
	}
	if (m_checkbox_autoRequeue->checkIfMouseUnchecked()) {
		m_autoRequeueToggle = false;
	}

	m_searchAnimtimer += dt;
	float searchAnimFactor = fmod(m_searchAnimtimer, 1.f);
	float searchAnim = searchAnimation(searchAnimation(searchAnimFactor));
	m_searching_animGroup->setRotation(searchAnim * 360.f);

	m_text_autoRequeue->setVisibility(m_autoRequeueEnabled);
	if (m_autoRequeueEnabled) {
		m_autoRequeueTimer += dt;
		if (m_autoRequeueTimer >= m_autoRequeueTimerDuration) {
			m_autoRequeueTimer = 0.f;
			m_autoRequeueEnabled = false;
			matchmaker.startMatchmaking();
		}

		const std::wstring requeueString = L"Requeuing in " + std::to_wstring((int)ceil(m_autoRequeueTimerDuration - m_autoRequeueTimer));
		m_text_autoRequeue->setText(requeueString);
	}
}

void QuickplayUIState::draw()
{
}

void QuickplayUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();
	m_title->render();

	m_group->render();

	m_groupMatchmakingWidget->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void QuickplayUIState::applyLocalizedTexts()
{
	if (m_title)
		m_title->setText(Localization::getInstance().getWString(L"ui.quickplay.title"));

	// Game mode cards
	if (m_modeOption_4ffa)
	{
		m_modeOption_4ffa->setTitle(Localization::getInstance().getWString(L"ui.quickplay.game_modes.brawl.title"));
		m_modeOption_4ffa->setDescription(Localization::getInstance().getWString(L"ui.quickplay.game_modes.brawl.description"));
		m_modeOption_4ffa->setLockText(Localization::getInstance().getWString(L"ui.common.disabled"));
	}
	if (m_modeOption_8ffa)
	{
		m_modeOption_8ffa->setTitle(Localization::getInstance().getWString(L"ui.quickplay.game_modes.mayhem.title"));
		m_modeOption_8ffa->setDescription(Localization::getInstance().getWString(L"ui.quickplay.game_modes.mayhem.description"));
		m_modeOption_8ffa->setLockText(Localization::getInstance().getWString(L"ui.common.disabled"));
	}
	if (m_modeOption_2tms)
	{
		m_modeOption_2tms->setTitle(Localization::getInstance().getWString(L"ui.quickplay.game_modes.armageddon.title"));
		m_modeOption_2tms->setDescription(Localization::getInstance().getWString(L"ui.quickplay.game_modes.armageddon.description"));
		m_modeOption_2tms->setLockText(Localization::getInstance().getWString(L"ui.common.disabled"));
	}
	if (m_modeOption_4tms)
	{
		m_modeOption_4tms->setTitle(Localization::getInstance().getWString(L"ui.quickplay.game_modes.war.title"));
		m_modeOption_4tms->setDescription(Localization::getInstance().getWString(L"ui.quickplay.game_modes.war.description"));
		m_modeOption_4tms->setLockText(Localization::getInstance().getWString(L"ui.common.disabled"));
	}

	// Matchmaking button
	if (m_button_matchmake)
		m_button_matchmake->setText(Localization::getInstance().getWString(m_inMatchmaking ? L"ui.quickplay.stop_searching" : L"ui.quickplay.find_match"));

	// Auto requeue label
	if (m_text_autoRequeueLabel)
		m_text_autoRequeueLabel->setText(Localization::getInstance().getWString(L"ui.quickplay.auto_requeue"));

	// Searching spinner text
	if (m_searching_animText)
		m_searching_animText->setText(Localization::getInstance().getWString(L"ui.quickplay.searching"));
}

void QuickplayUIState::play()
{
	IO::get()->setMouseModeAbsolute();
	applyLocalizedTexts();
}

void QuickplayUIState::pause()
{
	if (m_autoRequeueToggle) {
		m_autoRequeueEnabled = true;
	}
}

void QuickplayUIState::restart()
{
}
