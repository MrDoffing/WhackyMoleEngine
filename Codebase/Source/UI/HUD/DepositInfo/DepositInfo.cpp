#include "pch.h"
#include "DepositInfo.h"
#include "Network.h"

void DepositInfo::checkStationId(int id)
{
	if (!m_stationIcons.count(id))
	{
		m_stationIcons[id] = StationInfo();
		m_nrOfStations++;

		float spacing = 100.0f;
		float2 baseCoords = float2(50.0f + m_nrOfStations * spacing, 0.f);
		float2 iconSize = float2(80.0f, 80.0f);
		float textBellowDeposit = 50.0f;
		m_stationIcons[id].background = std::make_shared<UIRectangle>(UIPosition(baseCoords, iconSize, HorAlign::Center, VerAlign::Top));
		m_stationIcons[id].background->setRoundness(20.0f);
		m_stationIcons[id].background->setSolidFillColor(Color(0x251F25, 1.0f));

		m_stationIcons[id].stationIcon = std::make_shared<SVGLoader>(UIPosition(baseCoords, float2(60.0f, 60.0f), HorAlign::Center, VerAlign::Top), L"DepositStation.svg");

		std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 25.0f);
		titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

		m_stationIcons[id].inventoryText = std::make_shared<Text>(
			UIPosition(float2(baseCoords.x, 20.0f),
				float2(60.0f, 60.0f), 
				HorAlign::Center, 
				VerAlign::Top), 
			titleTextFormat, L"TEMP");

		m_stationIcons[id].countdownText = std::make_shared<Text>(
			UIPosition(float2(baseCoords.x, textBellowDeposit),
				float2(60.0f, 60.0f), 
				HorAlign::Center, 
				VerAlign::Top), 
			titleTextFormat, 
			L"TEMP");
	}
}

void DepositInfo::draw(const D2D1::Matrix3x2F& transform)
{
	for (auto& si : m_stationIcons)
		si.second.render(transform);
}

void DepositInfo::refreshUI()
{
}

DepositInfo::DepositInfo()
{
	attach<DepositActiveEvent>();
	attach<DepositInfoEvent>();
}

DepositInfo::~DepositInfo()
{
}

void DepositInfo::update(float dt)
{
	for (auto &si : m_stationIcons)
	{
		if (si.second.inactiveTimer > 0.0)
		{
			si.second.inactiveTimer -= dt;
			si.second.countdownText->setText(std::to_wstring(int(ceil(si.second.inactiveTimer))));
		}
	}
}

void DepositInfo::onEvent(const Event* e)
{
	UIComponent::onEvent(e);

	EventID id = e->getID();

	if (DepositActiveEvent::getEventID() == id)
	{
		const DepositActiveEvent* v = static_cast<const DepositActiveEvent*>(e);

		int id = v->stationId;
		checkStationId(id);

		if (v->active)
		{
			m_stationIcons[id].inventoryText->setText(L"0%");
			m_stationIcons[id].countdownText->setText(L"");
			m_stationIcons[id].inactiveTimer = 0.0;
			m_stationIcons[id].stationIcon->load(m_DepositNormal);
			m_stationIcons[id].stationIcon->setOpacity(1.f);
			m_stationIcons[id].inventoryText->setOpacity(1.f);
			m_stationIcons[id].inventoryText->setColor(Color(0x251F25, 1.0f));
		}
		else
		{
			m_stationIcons[id].countdownText->setText(std::to_wstring(int(ceil(v->inactiveDuration))));
			m_stationIcons[id].inactiveTimer = v->inactiveDuration;
			m_stationIcons[id].stationIcon->load(m_DepositEmpty);

			m_stationIcons[id].inventoryText->setColor(Color(0x251F25, 1.0f));
			m_stationIcons[id].inventoryText->setText(L"X");
		}
	}
	if (DepositInfoEvent::getEventID() == id)
	{
		const DepositInfoEvent* v = static_cast<const DepositInfoEvent*>(e);

		int id = v->stationId;
		checkStationId(id);

		if (m_stationIcons[id].inactiveTimer <= 0.0)
			m_stationIcons[id].inventoryText->setText(std::to_wstring(100 * v->stationInventory / v->stationCapacity) + L"%");

		if ((100 * v->stationInventory / v->stationCapacity) > 50) 
		{
			m_stationIcons[id].stationIcon->load(m_DepositFull);
			m_stationIcons[id].inventoryText->setColor(Color(0xFFFFFF, 1.0f));
		}
	}
}
