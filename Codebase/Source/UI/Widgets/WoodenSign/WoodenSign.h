#pragma once
#include "_UIWidgets.h"
#include "SoundEntity.h"

class WoodenSign : public UIComponent {
private:
	std::shared_ptr<UIGroup> m_root;

	const float2 m_plankSize = float2(503.0f, 160.4f);
	const float2 m_poleSize = float2(69.6f, 333.4f);
	const float2 m_screwSize = float2(20.2f, 20.2f);
	const float m_messagePadding = 30.0f;
	const float m_signPadding = 75.0f;
	const float m_fontSize = 50.0f;
	const float2 m_messageSize = float2(m_plankSize.x - m_messagePadding, m_plankSize.y - m_messagePadding);

	float m_messageAnimationTimer = 0;
	float m_messageAnimationSpeed = 2.0f;
	float m_messageClickAnimationSpeed = 2.0f;
	std::shared_ptr<SVGLoader> m_plank;
	std::shared_ptr<SVGLoader> m_pole;
	std::shared_ptr<SVGLoader> m_screw;
	std::shared_ptr<Text> m_message;
	SoundEntity m_messageboardHit;
	void refreshUI() override;
public:
	WoodenSign() noexcept;
	virtual ~WoodenSign() = default;
	void update(float dt);
	void onEvent(const Event* e) override;
};