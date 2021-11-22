#include "pch.h"
#include "HotSpotEventNotice.h"

HotspotEventNotice::HotspotEventNotice(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text)	
{
	m_text = std::make_unique<Text>(position, textFormat, text);
	m_visibilityDuration = 5;
	m_timer = m_visibilityDuration;
	attach<HotspotSpawnedEvent>();

}

HotspotEventNotice::~HotspotEventNotice()
{
}

void HotspotEventNotice::update(double dt)
{
	m_timer += (float)dt;
	if(m_timer > m_visibilityDuration)
		m_text->setColor(0xffffff, 0.0f);
	else
		m_text->setColor(0xffffff, 1.0f);

}

void HotspotEventNotice::setTimer(float time)
{
	m_timer = time;
}

void HotspotEventNotice::onEvent(const Event* e)
{
	setTimer();
}

void HotspotEventNotice::render()
{
	m_text->render();
}
