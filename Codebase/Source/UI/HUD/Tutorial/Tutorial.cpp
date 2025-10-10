#include "pch.h"
#include "Tutorial.h"
#include "Controls.h"
#include "Localization.h"
#include "Network.h"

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
}

void Tutorial::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_textBackground->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(screenSize.x - (m_tutorialPadding * 2.0f) * scale, m_tutorialHeight * scale), HorAlign::Center, VerAlign::Top));

}

Tutorial::Tutorial()
{
	EventListener::attach<Event_ClaimedPowerupShard>();
	EventListener::attach<HitMineralEvent>();
	EventListener::attach<PlayerNearDepositStationEvent>();
	EventListener::attach<UpdateKillfeedEvent>();

	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_tutorial = std::make_shared<UIGroup>();
	m_objectives = std::make_shared<UIGroup>();
	m_root->addChild(m_tutorial);
	m_root->addChild(m_objectives);

	m_objectiveFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_objectiveFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_tutorialFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_objectiveFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_textBackground = std::make_shared<UIRectangle>();
	m_tutorialText = std::make_unique<Text>(UIPosition(), m_tutorialFormat, Localization::getWString(L"ui.tutorial.objective.mine_minerals"));
	m_tutorialInput = std::make_shared<keyIcon>(float2(0.0f, 0.0f), keyIcon::ButtonSize::MEDIUM, Controls::ControlFunction::PRIMARY, ConsoleType::DYNAMIC);
	m_tutorial->addChild(m_textBackground);
	m_textBackground->addChild(m_tutorialText);
	m_textBackground->addChild(m_tutorialInput);	

	for (size_t i = 0; i < NR_OF_OBJECTIVES; i++)
	{
		std::shared_ptr<UIRectangle> checkBox = std::make_shared<UIRectangle>();
		checkBox->setVisibility(false);
		m_objectives->addChild(checkBox);
		m_checkbox.push_back(checkBox);

		std::shared_ptr<CustomText> objective = std::make_shared<CustomText>(UIPosition(), m_objectiveFormat, L"");
		objective->setVisibility(false);
		m_objectives->addChild(objective);
		m_objective.push_back(objective);
	}

	//Localization::getWString(L"ui.tutorial.title")
	//Localization::getWString(L"ui.tutorial.objective.mine_minerals")

}

Tutorial::~Tutorial()
{
}

void Tutorial::init()
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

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
}

void Tutorial::update(float dt)
{
	if (Controls::controlDown(Controls::MOVEMENT))
		m_tutorialCurrent.grappleTime = min(m_tutorialCurrent.grappleTime + dt, m_tutorialObjective.grappleTime);
	if (Controls::controlDown(Controls::SCANNER))
		m_tutorialCurrent.scannerTime = min(m_tutorialCurrent.scannerTime + dt, m_tutorialObjective.scannerTime);

	m_miningDone = m_tutorialCurrent.minedMinerals >= m_tutorialObjective.minedMinerals;
	m_shardsDone = m_tutorialCurrent.shardPickups >= m_tutorialObjective.shardPickups;
	m_grappleDone = m_tutorialCurrent.grappleTime >= m_tutorialObjective.grappleTime;
	m_scannerDone = m_tutorialCurrent.scannerTime >= m_tutorialObjective.scannerTime;
	m_botKillsDone = m_tutorialCurrent.botKills >= m_tutorialObjective.botKills;

	if (!m_miningDone)
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.mine_minerals") + L" [" + Controls::getBinding(Controls::PRIMARY) + L"]");
	else if (!m_shardsDone)
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.pick_up_shards") + L"\n" + Localization::getWString(L"ui.tutorial.objective.switch_to_bomb") + L" [" + Controls::getBinding(Controls::INTERACT) + L"]");
	else if (!m_grappleDone)
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.use_grappling_hook") + L" [" + Controls::getBinding(Controls::MOVEMENT) + L"]");
	else if (!m_scannerDone)
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.use_scanner") + L" [" + Controls::getBinding(Controls::SCANNER) + L"]");
	else if (!m_botKillsDone)
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.kill_bots"));
	else
		m_tutorialText->setText(Localization::getWString(L"ui.tutorial.objective.deposit_minerals"));

	m_mineBox->setText(Localization::getWString(L"ui.tutorial.task.mine_minerals") + L" (" + std::to_wstring(m_tutorialCurrent.minedMinerals) + L"/" + std::to_wstring(m_tutorialObjective.minedMinerals) + L")");
	m_mineBox->setCheckedStatus(m_miningDone);
	m_shardBox->setText(Localization::getWString(L"ui.tutorial.task.pick_up_shards") + L" (" + std::to_wstring(m_tutorialCurrent.shardPickups) + L"/" + std::to_wstring(m_tutorialObjective.shardPickups) + L")");
	m_shardBox->setCheckedStatus(m_shardsDone);
	m_grappleBox->setText(Localization::getWString(L"ui.tutorial.task.use_grappling_hook") + L" (" + std::format(L"{0:.1f}", m_tutorialCurrent.grappleTime) + L"/" + std::format(L"{0:.1f}", m_tutorialObjective.grappleTime) + L"s)");
	m_grappleBox->setCheckedStatus(m_grappleDone);
	m_scannerBox->setText(Localization::getWString(L"ui.tutorial.task.use_scanner") + L" (" + std::format(L"{0:.1f}", m_tutorialCurrent.scannerTime) + L"/" + std::format(L"{0:.1f}", m_tutorialObjective.scannerTime) + L"s)");
	m_scannerBox->setCheckedStatus(m_scannerDone);
	m_botKillBox->setText(Localization::getWString(L"ui.tutorial.task.kill_bots") + L" (" + std::to_wstring(m_tutorialCurrent.botKills) + L"/" + std::to_wstring(m_tutorialObjective.botKills) + L")");
	m_botKillBox->setCheckedStatus(m_botKillsDone);
	m_depositBox->setText(Localization::getWString(L"ui.tutorial.task.deposit_minerals") + L" (" + std::to_wstring(m_tutorialCurrent.depositMinerals) + L"/" + std::to_wstring(m_tutorialObjective.depositMinerals) + L")");
	m_depositBox->setCheckedStatus(m_tutorialCurrent.depositMinerals >= m_tutorialObjective.depositMinerals);

	if (!m_botsActivated && m_miningDone && m_shardsDone && m_grappleDone && m_scannerDone)
	{
		// Activate bots when other objectives are done
		m_botsActivated = true;
		m_botKillBox->setTextColor(Color(float4(1.f)));
		m_botKillBox->setCheckBoxColor(Color(0xc7dcd0, 1.0f), Color(0xffffff, 1.0f), Color(0xc7dcd0, 1.0f));
		TutorialBotEvent e;
		e.dispatch();
	}
	if (!m_stationActivated	&& m_miningDone	&& m_shardsDone	&& m_grappleDone && m_scannerDone && m_botKillsDone)
	{
		// Activate station when other objectives are done
		m_stationActivated = true; 
		m_depositBox->setTextColor(Color(float4(1.f)));
		m_depositBox->setCheckBoxColor(Color(0xc7dcd0, 1.0f), Color(0xffffff, 1.0f), Color(0xc7dcd0, 1.0f));
		TutorialStationEvent e;
		e.dispatch();
	}
}
