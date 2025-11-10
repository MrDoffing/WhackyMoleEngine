#pragma once
#include "Text.h"
#include "SoundEntity.h"

class HotspotEventNotice : public UIComponent
{
private:
	std::shared_ptr<Text> m_text;
	float m_timer;
	float m_visibilityDuration;

	SoundEntity m_hotspotSound;
	bool m_played = false;

	void refreshUI() override;
public:
	HotspotEventNotice(UIPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text);
	~HotspotEventNotice();

	void update(float dt);
	void setTimer(float time = 0.f);
	void setText(const std::wstring& text);
	void onEvent(const Event* e) override;
};

