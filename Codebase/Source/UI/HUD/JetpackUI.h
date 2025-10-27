#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "UIRectangle.h"

class JetpackUI : public UIComponent
{
private:
	bool m_enabled = false;

	static const int SEGMENT_COLOR_COUNT = 5;
	static const int SEGMENT_COUNT = 20;
	const float m_totalHeight = 300.f;
	const float m_segmentHeight = m_totalHeight / SEGMENT_COUNT;
	const float m_segmentWidth = 10.f;
	const float m_segmentWidthStep = 5.f;
	const float m_segmentLineThickness = 2.f;
	const float m_skewRange = 35.f;
	const float m_skewStep = m_skewRange / SEGMENT_COUNT;
	const float m_opacity = 0.5f;
	const float3 m_backgroundColor = float3(0, 0, 0);
	const float3 m_backgroundFlashColor = float3(1, 0, 0);
	const float3 m_topFillColor = float3(17 / 255.f, 44 / 255.f, 153 / 255.f);
	const float3 m_bottomFillColor = float3(103 / 255.f, 164 / 255.f, 224 / 255.f);

	std::shared_ptr<UIGroup> m_group;
	std::array<std::shared_ptr<UIRectangle>, SEGMENT_COUNT> m_segments;
	std::array<std::shared_ptr<UIRectangle>, SEGMENT_COUNT> m_backgroundSegments;
	std::vector<std::shared_ptr<UIRectangle>> m_recShapes;

	float m_normalizedJetpackCharge = 0.f; // normalized jetpack charge. 0 = no charge, 1 = full charge.

	const float m_hideDelayTime = 1.f; // delay until fade starts to kick in
	float m_hideTimer = 0.f;
	const float m_fadeInDuration = 0.1f;
	const float m_fadeOutDuration = 0.5f;
	float m_opacityInterpolation = 0.f; // widget fades in and out when unchanged
	const float m_flashDuration = 1.5f; 
	float m_flashTimer = 0.f; // background flahses red when charge is empty

private:
	void draw(const D2D1::Matrix3x2F& transform) override;
	void refreshUI() override;

	void updateSegments();
	void updateBackgroundSegments();
	void updateOpacity();

public:
	void setCharge(float charge);

	void update(float dt);

	JetpackUI();
};