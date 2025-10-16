#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "UIEllipse.h"
#include "UIRectangle.h"
#include "Palette.h"
#include "Image.h"

class ScannerUI : public UIComponent
{
private:
	bool m_enabled = false;

	// Properties
	const float m_outerRadius = 75.f;
	const float m_innerRadius = 60.f;
	const float m_tickRadius = (m_outerRadius + m_innerRadius) / 2.f;
	const float m_scannerSvgRadius = 54.25f;
	const float m_outlineThickness = 3.f;

	// Tick Properties
	const float m_tickThickness = 6.f;
	const float m_tickFilled = 1.3f * 10.f;
	const float m_tickEmpty = 0.25f * 10.f;

	// Colors
	Color m_tickColor;
	const Color m_tickColor_default = Color(0x37f6f9, 1.f);
	const Color m_tickColor_flash = Color(0xa2f9fa, 1.f);
	const Color m_tickColor_unavailable = Color(0x1f5f61, 1.f);
	const Color m_backgroundTickColor_default = Color(float3::One * 0.1f, 1.f);
	const Color m_backgroundTickColor_redFlash = Color(0xeb4034, 1.f);
	const Color m_pulseColor_start = UIPalette::White;
	const Color m_pulseColor_end = UIPalette::Transparent;
	
	// empty flash
	const float m_emptyFlashDuration = 1.2f;
	const int m_emptyFlashCycles = 3;
	float m_emptyFlashTimer = 0.f;

	// full flash
	const float m_fullFlashDuration = 1.f;
	const int m_fullFlashCycles = 2;
	float m_fullFlashTimer = 0.f;

	// Pulse Effect
	const float m_pulseDuration = 1.3f;
	const float m_pulseRadius = 100.f;
	float m_pulseTimer = 0.f;

	// Scanner Properties
	bool m_waitingForFullCharge = false;
	bool m_isActive = false;
	float m_normCharge = 0.f;

	// UI Elements
	std::shared_ptr<UIGroup> m_group;
	std::vector<std::shared_ptr<UIRectangle>> m_ticks;
	std::vector<std::shared_ptr<UIRectangle>> m_backgroundTicks;
	std::shared_ptr<UIEllipse> m_pulseEllipse;
	std::shared_ptr<Image> m_scannerImage;

private:
	void draw(const D2D1::Matrix3x2F& transform) override;
	void refreshUI() override;

	void updateSegments();
	void updateBackgroundSegments();
	void updateOpacity();

public:
	void setCharge(float charge, bool isActive, bool waitingForFullCharge);

	void update(float dt);

	ScannerUI();
};