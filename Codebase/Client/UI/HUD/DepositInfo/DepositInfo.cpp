#include "pch.h"
#include "DepositInfo.h"
#include "Client.h"

void DepositInfo::checkStationId(int id)
{
	if (!m_stationIcons.count(id))
	{
		m_stationIcons[id] = StationInfo();
		m_nrOfStations++;

		m_stationIcons[id].stationIcon = std::make_shared<SVGLoader>(GridPosition(GRID_X(18 + m_nrOfStations * 3), GRID_Y::YMIN, 60.0f, 60.0f, GRID_POSITION_TYPE::TOP), L"depositIconV2.svg");

		std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
		titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
		m_stationIcons[id].inventoryText = std::make_shared<Text>(GridPosition(GRID_X(18 + m_nrOfStations * 3), GRID_Y::Y2, 60.0f, 60.0f, GRID_POSITION_TYPE::TOP), titleTextFormat, L"TEMP");
	}
}

DepositInfo::DepositInfo()
{
	attach<DepositActiveEvent>();
	attach<DepositInfoEvent>();
}

DepositInfo::~DepositInfo()
{
}

void DepositInfo::update(double dt)
{
	for (auto &si : m_stationIcons)
	{
		if (si.second.inactiveTimer > 0.0 && (Client::getInstance()->m_gameState == ClientGameState::inGame || Client::getInstance()->m_gameState == ClientGameState::offline))
		{
			si.second.inactiveTimer -= dt;
			si.second.inventoryText->setText(std::to_wstring(int(ceil(si.second.inactiveTimer))));
		}
	}
}

void DepositInfo::render()
{
	for (auto &si : m_stationIcons)
		si.second.render();
}

void DepositInfo::onEvent(const Event* e)
{
	EventID id = e->getID();

	if (DepositActiveEvent::getEventID() == id)
	{
		const DepositActiveEvent* v = static_cast<const DepositActiveEvent*>(e);

		int id = v->stationId;
		checkStationId(id);

		if (v->active)
		{
			m_stationIcons[id].inventoryText->setText(L"0%");
			m_stationIcons[id].inactiveTimer = 0.0;
			m_stationIcons[id].stationIcon->setOpacity(1.f);
			m_stationIcons[id].inventoryText->setOpacity(1.f);
		}
		else
		{
			m_stationIcons[id].inventoryText->setText(std::to_wstring(int(ceil(v->inactiveDuration))));
			m_stationIcons[id].inactiveTimer = v->inactiveDuration;
			m_stationIcons[id].stationIcon->setOpacity(0.7f);
			m_stationIcons[id].inventoryText->setOpacity(0.7f);
		}
	}
	if (DepositInfoEvent::getEventID() == id)
	{
		const DepositInfoEvent* v = static_cast<const DepositInfoEvent*>(e);

		int id = v->stationId;
		checkStationId(id);

		if (m_stationIcons[id].inactiveTimer <= 0.0)
			m_stationIcons[id].inventoryText->setText(std::to_wstring(100 * v->stationInventory / v->stationCapacity) + L"%");
	}
}
