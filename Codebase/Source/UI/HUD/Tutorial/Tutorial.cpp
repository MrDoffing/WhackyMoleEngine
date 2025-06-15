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

	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_tutorialText = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::Y3, 500.0f, 500.0f, GRID_POSITION_TYPE::TOP_LEFT), textFormat, L"");
	m_tutorialText->setIsRootParent(true);
}

void Tutorial::update(double dt)
{
	if (Controls::controlDown(Controls::MOVEMENT))
		m_tutorialCurrent.grappleTime = min(m_tutorialCurrent.grappleTime + dt, m_tutorialObjective.grappleTime);
	if (Controls::controlDown(Controls::SCANNER))
		m_tutorialCurrent.scannerTime = min(m_tutorialCurrent.scannerTime + dt, m_tutorialObjective.scannerTime);

	std::string mineText = "Mine Minerals using Pickaxe: " + std::to_string(m_tutorialCurrent.minedMinerals) + "/" + std::to_string(m_tutorialObjective.minedMinerals) + "\n";
	std::string shardText = "Mine Mineral Shards from Bomb: " + std::to_string(m_tutorialCurrent.shardPickups) + "/" + std::to_string(m_tutorialObjective.shardPickups) + "\n";
	std::string grappleText = "Use Grappling Hook: " + std::to_string(m_tutorialCurrent.grappleTime) + "/" + std::to_string(m_tutorialObjective.grappleTime) + "s\n";
	std::string scannerText = "Use Scanner: " + std::to_string(m_tutorialCurrent.scannerTime) + "/" + std::to_string(m_tutorialObjective.scannerTime) + "s\n";
	std::string depositText = "Deposit Minerals: " + std::to_string(m_tutorialCurrent.depositMinerals) + "/" + std::to_string(m_tutorialObjective.depositMinerals) + "\n";
	m_tutorialText->setText("Tutorial:\n" + mineText + shardText + grappleText + scannerText + depositText);

	if (!m_stationActivated
		&& m_tutorialCurrent.minedMinerals >= m_tutorialObjective.minedMinerals
		&& m_tutorialCurrent.shardPickups >= m_tutorialObjective.shardPickups
		&& m_tutorialCurrent.grappleTime >= m_tutorialObjective.grappleTime
		&& m_tutorialCurrent.scannerTime >= m_tutorialObjective.scannerTime)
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
}
