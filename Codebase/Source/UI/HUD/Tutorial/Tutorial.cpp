#include "pch.h"
#include "Tutorial.h"
#include "Controls.h"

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
}

Tutorial::Tutorial()
{
	EventListener::attach<Event_ClaimedPowerupShard>();
	EventListener::attach<HitMineralEvent>();
	EventListener::attach<PlayerNearDepositStationEvent>();
}

Tutorial::~Tutorial()
{
}

void Tutorial::init()
{
	m_tutorialObjective.minedMinerals = 10;
	m_tutorialObjective.shardPickups = 10;
	m_tutorialObjective.grappleTime = 5.0;
	m_tutorialObjective.scannerTime = 2.0;
	m_tutorialObjective.depositMinerals = 20;

	m_tutorialCurrent.minedMinerals = 0;
	m_tutorialCurrent.shardPickups = 0;
	m_tutorialCurrent.grappleTime = 0;
	m_tutorialCurrent.scannerTime = 0;
	m_tutorialCurrent.depositMinerals = 0;

	std::shared_ptr<TextFormat> titleFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 22.0f);
	titleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_tutorialText = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::Y3, 200.0f, 25.0f, GRID_POSITION_TYPE::TOP_LEFT), titleFormat, L"Tutorial:");

	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_mineBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X12, GRID_Y::Y4, 20.0f, 20.0f, GRID_POSITION_TYPE::TOP_LEFT), textFormat, L"", 255.f);
	m_shardBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X12, GRID_Y::Y5, 20.0f, 20.0f, GRID_POSITION_TYPE::TOP_LEFT), textFormat, L"", 255.f);
	m_grappleBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X12, GRID_Y::Y6, 20.0f, 20.0f, GRID_POSITION_TYPE::TOP_LEFT), textFormat, L"", 255.f);
	m_scannerBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X12, GRID_Y::Y7, 20.0f, 20.0f, GRID_POSITION_TYPE::TOP_LEFT), textFormat, L"", 255.f);
	m_depositBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X12, GRID_Y::Y8, 20.0f, 20.0f, GRID_POSITION_TYPE::TOP_LEFT), textFormat, L"", 255.f);

	std::shared_ptr<TextFormat> objectiveFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 32.0f);
	objectiveFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	m_currentObjectiveText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y3, 800.0f, 50.0f, GRID_POSITION_TYPE::TOP), objectiveFormat, L"Mine Minerals using Pickaxe");
}

void Tutorial::update(double dt)
{
	if (Controls::controlDown(Controls::MOVEMENT))
		m_tutorialCurrent.grappleTime = min(m_tutorialCurrent.grappleTime + dt, m_tutorialObjective.grappleTime);
	if (Controls::controlDown(Controls::SCANNER))
		m_tutorialCurrent.scannerTime = min(m_tutorialCurrent.scannerTime + dt, m_tutorialObjective.scannerTime);

	m_miningDone = m_tutorialCurrent.minedMinerals >= m_tutorialObjective.minedMinerals;
	m_shardsDone = m_tutorialCurrent.shardPickups >= m_tutorialObjective.shardPickups;
	m_grappleDone = m_tutorialCurrent.grappleTime >= m_tutorialObjective.grappleTime;
	m_scannerDone = m_tutorialCurrent.scannerTime >= m_tutorialObjective.scannerTime;

	if (!m_miningDone)
		m_currentObjectiveText->setText(L"Mine Minerals using Pickaxe [" + Controls::getBinding(Controls::PRIMARY) + L"]");
	else if (!m_shardsDone)
		m_currentObjectiveText->setText(L"Pick up Shards from Exploded Minerals. \nSwitch to Bomb using: [" + Controls::getBinding(Controls::INTERACT) + L"]");
	else if (!m_grappleDone)
		m_currentObjectiveText->setText(L"Use your Grappling Hook [" + Controls::getBinding(Controls::MOVEMENT) + L"]");
	else if (!m_scannerDone)
		m_currentObjectiveText->setText(L"Use your Scanner [" + Controls::getBinding(Controls::SCANNER) + L"]");
	else
		m_currentObjectiveText->setText(L"Deposit your Minerals in the Deposit Station");

	m_mineBox->setText("Mine Minerals (" + std::to_string(m_tutorialCurrent.minedMinerals) + "/" + std::to_string(m_tutorialObjective.minedMinerals) + ")");
	m_mineBox->setCheckedStatus(m_miningDone);
	m_shardBox->setText("Pick up Shards (" + std::to_string(m_tutorialCurrent.shardPickups) + "/" + std::to_string(m_tutorialObjective.shardPickups) + ")");
	m_shardBox->setCheckedStatus(m_shardsDone);
	m_grappleBox->setText("Use Grappling Hook (" + std::format("{0:.1f}", m_tutorialCurrent.grappleTime) + "/" + std::format("{0:.1f}", m_tutorialObjective.grappleTime) + "s)");
	m_grappleBox->setCheckedStatus(m_grappleDone);
	m_scannerBox->setText("Use Scanner (" + std::format("{0:.1f}", m_tutorialCurrent.scannerTime) + "/" + std::format("{0:.1f}", m_tutorialObjective.scannerTime) + "s)");
	m_scannerBox->setCheckedStatus(m_scannerDone);
	m_depositBox->setText("Deposit Minerals (" + std::to_string(m_tutorialCurrent.depositMinerals) + "/" + std::to_string(m_tutorialObjective.depositMinerals) + ")");
	m_depositBox->setCheckedStatus(m_tutorialCurrent.depositMinerals >= m_tutorialObjective.depositMinerals);

	if (!m_stationActivated	&& m_miningDone	&& m_shardsDone	&& m_grappleDone && m_scannerDone)
	{
		// Activate station when other objectives are done
		m_stationActivated = true;
		TutorialStationEvent e;
		e.dispatch();
	}
}

void Tutorial::drawUI()
{
	m_tutorialText->render();
	m_mineBox->render();
	m_shardBox->render();
	m_grappleBox->render();
	m_scannerBox->render();
	m_depositBox->render();
	m_currentObjectiveText->render();
}
