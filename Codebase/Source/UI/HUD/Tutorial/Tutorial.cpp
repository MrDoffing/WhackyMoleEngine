#include "pch.h"
#include "Tutorial.h"
#include "Controls.h"
#include "Localization.h"
#include "Network.h"

void Tutorial::markCompletedObjective(int objective, int nextObjective)
{
	m_checkbox.at(objective)->setSolidFillColor(UIPalette::Tutorial::TutorialText);
	m_checkbox.at(objective)->setSolidOutline(UIPalette::Tutorial::TutorialText, m_checkboxOutline * this->getGlobalScale());
	//m_objective.at(objective)->setstrikeThrough(m_strikeThroughThickness * this->getGlobalScale(), 0.0f);
	m_objectives.at(objective)->setColor(UIPalette::Tutorial::TutorialText);
	if (nextObjective < NR_OF_OBJECTIVES)
	{
		m_checkbox.at(nextObjective)->setVisibility(true);
		m_objectives.at(nextObjective)->setVisibility(true);
	}
}

void Tutorial::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (Event_ClaimedPowerupShard::getEventID() == id) {
		m_tutorialCurrent.shardPickups = min(m_tutorialCurrent.shardPickups++, m_tutorialObjective.shardPickups);
	}
	else if (HitMineralEvent::getEventID() == id) {
		m_tutorialCurrent.minedMinerals = min(m_tutorialCurrent.minedMinerals++, m_tutorialObjective.minedMinerals);
	}
	else if (PlayerNearDepositStationEvent::getEventID() == id)
	{
		const PlayerNearDepositStationEvent* v = static_cast<const PlayerNearDepositStationEvent*>(e);
		m_tutorialCurrent.depositMinerals = min(max(v->stationInventory, m_tutorialCurrent.depositMinerals), m_tutorialObjective.depositMinerals);
	}
	else if (UpdateKillfeedEvent::getEventID() == id)
	{
		const UpdateKillfeedEvent* v = static_cast<const UpdateKillfeedEvent*>(e);
		if (v->killerId == Network::getInstance()->getClientId())
			m_tutorialCurrent.botKills++;
	}
	if (DelegateResolutionEvent::getEventID() == id)
	{
		const DelegateResolutionEvent* v = static_cast<const DelegateResolutionEvent*>(e);
		if ((float)v->clientHeight <= 720.f) {
			m_globalScale = 0.5f;
		}
		else if ((float)v->clientHeight <= 1080.f) {
			m_globalScale = 0.75f;
		}
		else if ((float)v->clientHeight <= 1600.f) {
			m_globalScale = 1.0f;
		}
		else if ((float)v->clientHeight <= 2160.f) {
			m_globalScale = 1.5f;
		}
		else {
			m_globalScale = 2.0f;
		}

		refreshUI();
		createHitBox();
	}
	else if (DelegateUIScaleEvent::getEventID() == id)
	{
		// Scale all widgets
		const DelegateUIScaleEvent* v = static_cast<const DelegateUIScaleEvent*>(e);
		m_customScale = v->percentage;
		refreshUI();
		createHitBox();
	}
}

void Tutorial::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_objectiveGroup->setTranslation(float2(m_objectiveOffset, m_objectiveOffset) * scale);
	m_tutorialGroup->setTranslation(float2(screenSize.x * 0.5f, m_tutorialOffset * scale));

	m_objectiveFormat->setFontSize(m_objectiveFontSize * scale);

	m_tutorialFormat->setFontSize(m_tutorialFontSize * scale);
	m_tutorialText->setFormat(m_tutorialFormat);
	m_tutorialText->refreshUI();

	float width = m_tutorialText->getTextMetrics().x + (((m_tutorialPadding * 2.0f) + m_tutorialInput->getIconSize().y + m_tutorialPadding) * scale);
	float height = m_tutorialText->getTextMetrics().y + (m_tutorialPadding * scale * 2.0f);

	if (m_objective == Objective::botKill || m_objective == Objective::deposit || m_objective == Objective::done)
	{
		m_tutorialInput->setVisibility(false);
		width = m_tutorialText->getTextMetrics().x + (m_tutorialPadding * 2.0f * scale);
	}

	m_textBackground->setUIPosition(UIPosition(float2((-width * 0.5f) - m_tutorialPadding, height * 0.5f), float2(width, height), HorAlign::Left, VerAlign::Center));
	m_tutorialText->setUIPosition(UIPosition(float2((-width * 0.5f), height * 0.5f), m_tutorialText->getTextMetrics(), HorAlign::Left, VerAlign::Center));

	//icons will always be HorAlign::Center, VerAlign::Bottom
	float inputX = (width * 0.5f) - ((width - m_tutorialText->getTextMetrics().x) * 0.5f);
	float inputY = (height * 0.5f) + (m_tutorialInput->getIconSize().y * scale * 0.5f);
	m_tutorialInput->setTranslation(float2(inputX, inputY));
	m_tutorialInput->setScale(scale);

	for (size_t i = 0; i < NR_OF_OBJECTIVES; i++)
	{
		m_checkbox.at(i)->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(m_checkboxSize, m_checkboxSize) * scale, HorAlign::Left, VerAlign::Top));
		m_checkbox.at(i)->setOutlineThickness(m_checkboxOutline * scale);
		m_checkbox.at(i)->setTranslation(float2(0.0f, (m_objectiveSpacing + m_checkboxSize) * (float)i * scale));

		m_objectives.at(i)->setFormat(m_objectiveFormat);
		m_objectives.at(i)->setUIPosition(UIPosition(float2(m_checkboxSize + m_checkboxSpacing, 0.0f) * scale, float2(500.0f, m_checkboxSize) * scale, HorAlign::Left, VerAlign::Top));
		m_objectives.at(i)->setTranslation(float2(0.0f, (m_objectiveSpacing + m_checkboxSize) * (float)i * scale));
	}
}

Tutorial::Tutorial()
{
	EventListener::attach<Event_ClaimedPowerupShard>();
	EventListener::attach<HitMineralEvent>();
	EventListener::attach<PlayerNearDepositStationEvent>();
	EventListener::attach<UpdateKillfeedEvent>();

	m_tutorialObjective.minedMinerals = 10;
	m_tutorialObjective.shardPickups = 10;
	m_tutorialObjective.grappleTime = 4.0;
	m_tutorialObjective.scannerTime = 2.0;
	m_tutorialObjective.depositMinerals = 20;
	m_tutorialObjective.botKills = 1;

	m_tutorialCurrent.minedMinerals = 0;
	m_tutorialCurrent.shardPickups = 0;
	m_tutorialCurrent.grappleTime = 0;
	m_tutorialCurrent.scannerTime = 0;
	m_tutorialCurrent.botKills = 0;

	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_tutorialGroup = std::make_shared<UIGroup>();
	m_objectiveGroup = std::make_shared<UIGroup>();
	m_root->addChild(m_tutorialGroup);
	m_root->addChild(m_objectiveGroup);

	m_objectiveFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_objectiveFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_tutorialFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_objectiveFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_textBackground = std::make_shared<UIRectangle>();
	m_textBackground->setSolidFillColor(UIPalette::Tutorial::Background);
	m_tutorialText = std::make_unique<Text>(UIPosition(), m_tutorialFormat, Localization::getWString(L"ui.tutorial.objective.mine_minerals"));
	m_tutorialText->setColor(UIPalette::Tutorial::TutorialText);
	m_tutorialInput = std::make_shared<keyIcon>(float2(0.0f, 0.0f), keyIcon::ButtonSize::LARGE, Controls::ControlFunction::PRIMARY, ConsoleType::DYNAMIC);
	m_tutorialGroup->addChild(m_textBackground);
	m_textBackground->addChild(m_tutorialText);
	m_textBackground->addChild(m_tutorialInput);	

	for (size_t i = 0; i < NR_OF_OBJECTIVES; i++)
	{
		std::shared_ptr<UIRectangle> checkBox = std::make_shared<UIRectangle>();
		checkBox->setSolidOutline(UIPalette::Tutorial::TutorialText, m_checkboxOutline);
		checkBox->setSolidFillColor(UIPalette::Tutorial::Checkbox);
		checkBox->setVisibility(false);
		m_objectiveGroup->addChild(checkBox);
		m_checkbox.push_back(checkBox);

		std::shared_ptr<Text> objective = std::make_shared<Text>(UIPosition(), m_objectiveFormat, L"");
		objective->setColor(UIPalette::Tutorial::TutorialText);
		objective->setVisibility(false);
		m_objectiveGroup->addChild(objective);
		m_objectives.push_back(objective);
	}

	m_checkbox.at(0)->setVisibility(true);
	m_objectives.at(0)->setVisibility(true);
	m_objectives.at(0)->setText(Localization::getWString(L"ui.tutorial.task.mine_minerals") + L" (" + std::to_wstring(m_tutorialCurrent.minedMinerals) + L"/" + std::to_wstring(m_tutorialObjective.minedMinerals) + L")");
	m_objectives.at(1)->setText(Localization::getWString(L"ui.tutorial.task.pick_up_shards") + L" (" + std::to_wstring(m_tutorialCurrent.shardPickups) + L"/" + std::to_wstring(m_tutorialObjective.shardPickups) + L")");
	m_objectives.at(2)->setText(Localization::getWString(L"ui.tutorial.task.use_grappling_hook") + L" (" + std::format(L"{0:.1f}", m_tutorialCurrent.grappleTime) + L"/" + std::format(L"{0:.1f}", m_tutorialObjective.grappleTime) + L"s)");
	m_objectives.at(3)->setText(Localization::getWString(L"ui.tutorial.task.use_scanner") + L" (" + std::format(L"{0:.1f}", m_tutorialCurrent.scannerTime) + L"/" + std::format(L"{0:.1f}", m_tutorialObjective.scannerTime) + L"s)");
	m_objectives.at(4)->setText(Localization::getWString(L"ui.tutorial.task.kill_bots") + L" (" + std::to_wstring(m_tutorialCurrent.botKills) + L"/" + std::to_wstring(m_tutorialObjective.botKills) + L")");
	m_objectives.at(5)->setText(Localization::getWString(L"ui.tutorial.task.deposit_minerals") + L" (" + std::to_wstring(m_tutorialCurrent.depositMinerals) + L"/" + std::to_wstring(m_tutorialObjective.depositMinerals) + L")");
	//Localization::getWString(L"ui.tutorial.title")
	//Localization::getWString(L"ui.tutorial.objective.mine_minerals")
	refreshUI();
}

void Tutorial::update(float dt)
{
	switch (m_tutorialState) {
	case Tutorial::Tutorial_FadeIn: {
		m_tutorialTimer += dt;
		m_tutorialAnimation = Map(m_tutorialTimer, 0, m_tutorialFadeTime, 0, 0.5f);
		m_tutorialOpacity = 1 - abs((float)pow(m_tutorialAnimation * 2 - 1, 3));
		m_tutorialAnimationOffset = (float)pow(m_tutorialAnimation * 2 - 1, 3);
		if (m_tutorialTimer > m_tutorialFadeTime) {
			m_tutorialTimer = 0;
			m_tutorialState = Tutorial_Visible;
			if (m_objective == Objective::botKill || m_objective == Objective::deposit || m_objective == Objective::done)
			{
				m_tutorialInput->setVisibility(false);
			}
			else {
				m_tutorialInput->setVisibility(true);
			}
		}
		break;
	}
	case Tutorial::Tutorial_Visible: {
		m_tutorialOpacity = 1.0f;
		m_tutorialAnimationOffset = 0.0f;
		bool activated = false;

		switch (m_objective)
		{
		case Tutorial::mining:
			if (m_miningDone)
			{
				markCompletedObjective(0, 1);
				m_objective = Tutorial::shards;
				m_tutorialInput->setVisibility(true);
				activated = true;
			}
			break;
		case Tutorial::shards:
			if (m_shardsDone)
			{
				markCompletedObjective(1, 2);
				m_objective = Tutorial::grapple;
				m_tutorialInput->setVisibility(true);
				activated = true;
			}
			break;
		case Tutorial::grapple:
			if (m_grappleDone)
			{
				markCompletedObjective(2, 3);
				m_objective = Tutorial::scanner;
				m_tutorialInput->setVisibility(true);
				activated = true;
			}
			break;
		case Tutorial::scanner:
			if (m_scannerDone)
			{
				markCompletedObjective(3, 4);
				m_objective = Tutorial::botKill;
				m_tutorialInput->setVisibility(false);
				activated = true;
			}
			break;
		case Tutorial::botKill:
			if (m_botKillsDone)
			{
				markCompletedObjective(4, 5);
				m_objective = Tutorial::deposit;
				m_tutorialInput->setVisibility(false);
				activated = true;
			}
			break;
		case Tutorial::deposit:
			if (m_depositDone)
			{
				markCompletedObjective(5, 6);
				m_tutorialInput->setVisibility(false);
				activated = true;
			}
			break;
		default:
			break;
		}

		if (activated) {
			m_tutorialTimer = 0;
			m_tutorialState = Tutorial_FadeOut;
		}
		break;
	}
	case Tutorial::Tutorial_FadeOut: {
		m_tutorialTimer += dt;
		m_tutorialAnimation = Map(m_tutorialTimer, 0, m_tutorialFadeTime, 0.5f, 1.f);
		m_tutorialOpacity = 1 - abs((float)pow(m_tutorialAnimation * 2 - 1, 3));
		m_tutorialAnimationOffset = (float)pow(m_tutorialAnimation * 2 - 1, 3);
		if (m_tutorialTimer > m_tutorialFadeTime) {
			m_tutorialTimer = 0;
			m_tutorialState = Tutorial_Hidden;
			m_tutorialInput->setVisibility(false);
		}
		break;
	}
	case Tutorial::Tutorial_Hidden: {
		m_tutorialTimer += dt;
		m_tutorialOpacity = 0.f;
		m_tutorialAnimationOffset = 0.f;
		if (m_tutorialTimer > m_tutorialHiddenTime) {
			m_tutorialTimer = 0;
			m_tutorialState = Tutorial_FadeIn;

			switch (m_objective)
			{
			case Tutorial::mining:
				m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.mine_minerals"));
				m_tutorialInput->setControlFunction(Controls::ControlFunction::PRIMARY);
				break;
			case Tutorial::shards:
				m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.pick_up_shards") + L"\n" + Localization::getWString(L"ui.tutorial.objective.switch_to_bomb"));
				m_tutorialInput->setControlFunction(Controls::ControlFunction::INTERACT);
				break;
			case Tutorial::grapple:
				m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.use_grappling_hook"));
				m_tutorialInput->setControlFunction(Controls::ControlFunction::MOVEMENT);
				break;
			case Tutorial::scanner:
				m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.use_scanner"));
				m_tutorialInput->setControlFunction(Controls::ControlFunction::SCANNER);
				break;
			case Tutorial::botKill:
				m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.kill_bots"));
				m_tutorialInput->setVisibility(false);
				break;
			case Tutorial::deposit:
				m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.deposit_minerals"));
				m_tutorialInput->setVisibility(false);
				break;
			case Tutorial::done:
				break;
			default:
				break;
			}
			
			refreshUI();
		}
		break;
	}
	default:
		break;
	}

	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_tutorialGroup->setTranslation(float2(screenSize.x * 0.5f, (m_tutorialOffset - m_tutorialAnimationOffset * m_tutorialFadeOffset) * getGlobalScale()));
	m_tutorialText->setOpacity(m_tutorialOpacity);
	m_textBackground->setSolidFillColor(Color(UIPalette::Tutorial::Background.m_color, m_tutorialOpacity));
	m_tutorialInput->updateKey();
	m_tutorialInput->setOpacity(m_tutorialOpacity);

	if (Controls::controlDown(Controls::MOVEMENT))
		m_tutorialCurrent.grappleTime = min(m_tutorialCurrent.grappleTime + dt, m_tutorialObjective.grappleTime);
	if (Controls::controlDown(Controls::SCANNER))
		m_tutorialCurrent.scannerTime = min(m_tutorialCurrent.scannerTime + dt, m_tutorialObjective.scannerTime);

	m_miningDone = m_tutorialCurrent.minedMinerals >= m_tutorialObjective.minedMinerals;
	m_shardsDone = m_tutorialCurrent.shardPickups >= m_tutorialObjective.shardPickups;
	m_grappleDone = m_tutorialCurrent.grappleTime >= m_tutorialObjective.grappleTime;
	m_scannerDone = m_tutorialCurrent.scannerTime >= m_tutorialObjective.scannerTime;
	m_botKillsDone = m_tutorialCurrent.botKills >= m_tutorialObjective.botKills;
	m_depositDone = m_tutorialCurrent.depositMinerals >= m_tutorialObjective.depositMinerals;

	switch (m_objective)
	{
	case Tutorial::mining:
		m_objectives.at(0)->setText(Localization::getWString(L"ui.tutorial.task.mine_minerals") + L" (" + std::to_wstring(m_tutorialCurrent.minedMinerals) + L"/" + std::to_wstring(m_tutorialObjective.minedMinerals) + L")");
		break;
	case Tutorial::shards:
		m_objectives.at(1)->setText(Localization::getWString(L"ui.tutorial.task.pick_up_shards") + L" (" + std::to_wstring(m_tutorialCurrent.shardPickups) + L"/" + std::to_wstring(m_tutorialObjective.shardPickups) + L")");
		break;
	case Tutorial::grapple:
		m_objectives.at(2)->setText(Localization::getWString(L"ui.tutorial.task.use_grappling_hook") + L" (" + std::format(L"{0:.1f}", m_tutorialCurrent.grappleTime) + L"/" + std::format(L"{0:.1f}", m_tutorialObjective.grappleTime) + L"s)");
		break;
	case Tutorial::scanner:
		m_objectives.at(3)->setText(Localization::getWString(L"ui.tutorial.task.use_scanner") + L" (" + std::format(L"{0:.1f}", m_tutorialCurrent.scannerTime) + L"/" + std::format(L"{0:.1f}", m_tutorialObjective.scannerTime) + L"s)");
		break;
	case Tutorial::botKill:
		m_objectives.at(4)->setText(Localization::getWString(L"ui.tutorial.task.kill_bots") + L" (" + std::to_wstring(m_tutorialCurrent.botKills) + L"/" + std::to_wstring(m_tutorialObjective.botKills) + L")");
		break;
	case Tutorial::deposit:
		m_objectives.at(5)->setText(Localization::getWString(L"ui.tutorial.task.deposit_minerals") + L" (" + std::to_wstring(m_tutorialCurrent.depositMinerals) + L"/" + std::to_wstring(m_tutorialObjective.depositMinerals) + L")");
		break;
	case Tutorial::done:
		break;
	default:
		break;
	}

	if (!m_botsActivated && m_miningDone && m_shardsDone && m_grappleDone && m_scannerDone)
	{
		// Activate bots when other objectives are done
		TutorialBotEvent e;
		e.dispatch();
		m_botsActivated = true;
	}
	if (!m_stationActivated	&& m_miningDone	&& m_shardsDone	&& m_grappleDone && m_scannerDone && m_botKillsDone)
	{
		// Activate station when other objectives are done
		TutorialStationEvent e;
		e.dispatch();
		m_stationActivated = true;
	}
}

void Tutorial::reloadLocalization()
{
	switch (m_objective)
	{
	case Objective::mining:
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.mine_minerals"));
		m_tutorialInput->setControlFunction(Controls::ControlFunction::PRIMARY);
		m_tutorialInput->setVisibility(true);
		break;
	case Objective::shards:
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.pick_up_shards") + L"\n" + Localization::getWString(L"ui.tutorial.objective.switch_to_bomb"));
		m_tutorialInput->setControlFunction(Controls::ControlFunction::INTERACT);
		m_tutorialInput->setVisibility(true);
		break;
	case Objective::grapple:
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.use_grappling_hook"));
		m_tutorialInput->setControlFunction(Controls::ControlFunction::MOVEMENT);
		m_tutorialInput->setVisibility(true);
		break;
	case Objective::scanner:
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.use_scanner"));
		m_tutorialInput->setControlFunction(Controls::ControlFunction::SCANNER);
		m_tutorialInput->setVisibility(true);
		break;
	case Objective::botKill:
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.kill_bots"));
		m_tutorialInput->setVisibility(false);
		break;
	case Objective::deposit:
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.deposit_minerals"));
		m_tutorialInput->setVisibility(false);
		break;
	case Objective::done:
	default:
		break;
	}

	refreshUI();
}