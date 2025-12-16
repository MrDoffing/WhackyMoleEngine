#include "pch.h"
#include "HotSpotEventNotice.h"

void HotspotEventNotice::refreshUI()
{
}

HotspotEventNotice::HotspotEventNotice(UIPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text)
{
	m_text = std::make_shared<Text>(position, textFormat, text);
	m_visibilityDuration = 3.5f;
	m_timer = m_visibilityDuration;
	m_hotspotSound.setSound("hotspotNotification");

	attach<HotspotSpawnedEvent>();

	UIComponent::addChild(m_text);
}

HotspotEventNotice::~HotspotEventNotice()
{
}

void HotspotEventNotice::update(float dt)
{
	m_timer += dt;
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
			m_hotspotSound.play();
		}
	}

}

void HotspotEventNotice::setTimer(float time)
{
	m_timer = time;
}

void HotspotEventNotice::setText(const std::wstring& text)
{
	if (m_text)
	{
		m_text->setText(text);
	}
}

void HotspotEventNotice::onEvent(const Event* e)
{
	UIComponent::onEvent(e);

	EventID id = e->getID();
	if (HotspotSpawnedEvent::getEventID() == id)
	{
		setTimer(0.f);
	}
}
