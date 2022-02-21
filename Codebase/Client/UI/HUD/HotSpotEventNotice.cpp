#include "pch.h"
#include "HotSpotEventNotice.h"

HotspotEventNotice::HotspotEventNotice(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text)	
{
	m_text = std::make_unique<Text>(position, textFormat, text);
	m_visibilityDuration = 2.5f;
	m_timer = m_visibilityDuration;
	m_hotspotSound.createSound("hotspot");
	m_hotspotSound.setEffects(false);

	attach<HotspotSpawnedEvent>();

}

HotspotEventNotice::~HotspotEventNotice()
{
}

void HotspotEventNotice::update(double dt)
{
	m_timer += (float)dt;
	if (m_timer > m_visibilityDuration)
	{
		m_text->setColor(0xffffff, 0.0f);
		m_played = false;
	}
	else
	{
		m_text->setColor(0xffffff, 1.0f);
		if (!m_played)
		{
			m_played = true;
			m_hotspotSound.play(false);
		}
	}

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
