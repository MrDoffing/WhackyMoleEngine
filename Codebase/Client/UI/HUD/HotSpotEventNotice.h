#pragma once
#include "Widgets/Text.h"
#include "Sound.h"

class HotspotEventNotice : public EventListener
{
private:
	std::unique_ptr<Text> m_text;
	float m_timer;
	float m_visibilityDuration;

	Sound m_hotspotSound;
	bool m_played = false;

public:
	HotspotEventNotice(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text);
	~HotspotEventNotice();

	void update(double dt);
	void setTimer(float time = 0.f);
	void onEvent(const Event* e) override;
	void render();
};

