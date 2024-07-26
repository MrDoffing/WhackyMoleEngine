#pragma once
#include "Text.h"
#include "SoundEntity.h"

class HotspotEventNotice : public EventListener
{
private:
	std::unique_ptr<Text> m_text;
	float m_timer;
	float m_visibilityDuration;

	SoundEntity m_hotspotSound;
	bool m_played = false;

public:
	HotspotEventNotice(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text);
	~HotspotEventNotice();

	void update(double dt);
	void setTimer(float time = 0.f);
	void onEvent(const Event* e) override;
	void render();
};

