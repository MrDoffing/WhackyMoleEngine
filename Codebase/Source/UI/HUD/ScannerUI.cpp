#include "pch.h"
#include "ScannerUI.h"

void ScannerUI::draw(const D2D1::Matrix3x2F& transform)
{
	if (!m_enabled)
		return;

	m_group->render(transform);
}

void ScannerUI::updateSegments()
{
	const float factor = m_normCharge;

	const float2 defaultSize(m_tickFilled, m_tickThickness);

	const float radiusLength = DirectX::XM_PI * m_tickRadius; // circle perimeter length

	float activeTickCount = (radiusLength * factor) / (m_tickFilled + m_tickEmpty);
	size_t partialTickIndex = (size_t)std::floor(activeTickCount); // integer part
	float partialTickFactor = activeTickCount - std::floor(activeTickCount); // decimal part
	partialTickFactor = Clamp<float>(
		Map(partialTickFactor, 0, 1, 0, (m_tickFilled + m_tickEmpty) / (m_tickFilled)), // fix tick factor in regards to empty space
		0, 1);

	for (size_t i = 0; i < m_ticks.size(); i++)
	{
		std::shared_ptr<UIRectangle> tick = m_ticks[i];

		float2 pos(0, 0);
		float2 size = defaultSize;
		if (i < partialTickIndex) {
			// use default
		}
		else if (i == partialTickIndex) {
			// partial
			size.x *= partialTickFactor;
		}
		else {
			// empty
			size.x = 0.f;
		}
		tick->setGridPosition(GridPosition(pos, size, HorAlign::Left, VerAlign::Center));
	}

}

void ScannerUI::setCharge(float charge, bool isActive, bool waitingForFullCharge)
{
	m_enabled = true;
	// charge
	float clampedCharge = Clamp<float>(charge, 0.f, 1.f);
	if (m_normCharge != clampedCharge) {
		m_normCharge = clampedCharge;
		updateSegments();
	}
	// isActive
	if (m_isActive != isActive) {
		m_isActive = isActive;
		if (isActive) {
			m_pulseTimer = 0.f;
		}
	}
	// waiting for charge
	if (m_waitingForFullCharge != waitingForFullCharge) {
		m_waitingForFullCharge = waitingForFullCharge;
		if (waitingForFullCharge) { // on unavailable scanner
			// handle empty flash start
			m_emptyFlashTimer = m_emptyFlashDuration;
		}
		else { // on available scanner
			// handle full flash start
			m_fullFlashTimer = m_fullFlashDuration;
		}
	}
}

void ScannerUI::update(double dt)
{
	if (!m_enabled)
		return;

	// handle empty flashing
	if (m_emptyFlashTimer != 0.f) {
		m_emptyFlashTimer = max(m_emptyFlashTimer - (float)dt, 0.f);
		// update background ticks color
		float factor = Clamp<float>(1.f - m_emptyFlashTimer / m_emptyFlashDuration, 0, 1);
		factor = 0.5f - 0.5f * cos(factor * DirectX::XM_PI * 2.f * (float)m_emptyFlashCycles);
		Color mixColor = Color(Lerp<float4>(m_backgroundTickColor_default.getRGBA(), m_backgroundTickColor_redFlash.getRGBA(), factor));
		for (auto tick : m_backgroundTicks)
			tick->setSolidFillColor(mixColor);
	}

	// handle full flashing
	if (m_fullFlashTimer != 0.f) {
		m_fullFlashTimer = max(m_fullFlashTimer - (float)dt, 0.f);
		// update background ticks color
		float factor = Clamp<float>(1.f - m_fullFlashTimer / m_fullFlashDuration, 0, 1);
		factor = 0.5f - 0.5f * cos(factor * DirectX::XM_PI * 2.f * (float)m_fullFlashCycles);
		Color mixColor = Color(Lerp<float4>(m_tickColor_unavailable.getRGBA(), m_tickColor_flash.getRGBA(), factor));
		m_tickColor = mixColor;
		for (auto tick : m_ticks)
			tick->setSolidFillColor(m_tickColor);
	}
	else {
		Color desiredColor = (m_waitingForFullCharge ? m_tickColor_unavailable : m_tickColor_default);
		Color currentColor = m_tickColor;
		Color nextColor = currentColor.getRGBA() + (desiredColor.getRGBA() - currentColor.getRGBA()) * (1.f - pow(0.001f, (float)dt));
		m_tickColor = nextColor;
		for (auto tick : m_ticks)
			tick->setSolidFillColor(m_tickColor);
	}

	// handle pulse effect
	if (m_isActive || m_pulseTimer != 0.f) {
		m_pulseTimer += (float)dt;
		if (m_pulseTimer > m_pulseDuration) {
			m_pulseTimer = 0.f;
		}
		float factor = Clamp<float>(m_pulseTimer / m_pulseDuration, 0, 1);
		Color pulseColor = Lerp<float4>(m_pulseColor_start.getRGBA(), m_pulseColor_end.getRGBA(), pow(factor, 0.5f));
		float pulseRadius = Lerp<float>(m_outerRadius, m_pulseRadius, factor);
		m_pulseEllipse->getOutlineBrush().setSolidColor(pulseColor);
		float2 pos(0, 0);
		float2 size = float2::One * pulseRadius * 2.f;
		m_pulseEllipse->setGridPosition(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
	}
	else {
		m_pulseEllipse->getOutlineBrush().setSolidColor(UIPalette::Transparent);
	}

	const float spinsPerSec = 1.f / 10.f;
	m_scannerImage->rotate((float)dt * 360.f * spinsPerSec);
}

ScannerUI::ScannerUI()
{
	m_group = std::make_shared<UIGroup>();
	m_group->setGridPosition(GridPosition(float2(0, 0), float2(0, 0)));

	{ // Pulse ellipse
		float2 pos(0, 0);
		float2 size = float2::One * m_pulseRadius * 2.f;
		std::shared_ptr<UIEllipse> shape = std::make_shared<UIEllipse>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_group->addChild(shape);
		shape->setSolidFillColor(UIPalette::Transparent);
		shape->setSolidOutline(UIPalette::White, m_outlineThickness);
		m_pulseEllipse = shape;
	}
	{ // background circle fade
		float2 pos(0, 0);
		float2 size = float2::One * m_outerRadius * 2.f;
		std::shared_ptr<UIEllipse> shape = std::make_shared<UIEllipse>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_group->addChild(shape);
		std::vector<D2D1_GRADIENT_STOP> gradientStops = {
			D2D1::GradientStop(0.00f, D2D1::ColorF(0x4f4f4f, 0xc4)),
			D2D1::GradientStop(0.77f, D2D1::ColorF(0x202020, 0xc6)),
			D2D1::GradientStop(0.77f, D2D1::ColorF(0x2f2f2f, 0xff)),
			D2D1::GradientStop(1.00f, D2D1::ColorF(0x2f2f2f, 0xff))
		};
		shape->getFillBrush().createRadialGradient(pos, size, float2::Zero, gradientStops);
	}
	{ // outline line outer
		float2 pos(0, 0);
		float2 size = float2::One * m_outerRadius * 2.f;
		std::shared_ptr<UIEllipse> shape = std::make_shared<UIEllipse>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_group->addChild(shape);
		shape->setSolidFillColor(UIPalette::Transparent);
		//shape->setSolidOutline(UIPalette::White, m_outlineThickness);
	}
	{ // outline line inner
		float2 pos(0, 0);
		float2 size = float2::One * m_innerRadius * 2.f;
		std::shared_ptr<UIEllipse> shape = std::make_shared<UIEllipse>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
		m_group->addChild(shape);
		shape->setSolidFillColor(UIPalette::Transparent);
		shape->setSolidOutline(UIPalette::White, m_outlineThickness);
	}
	{ // scanner icon
		float2 pos(0, 0);
		float2 size = float2::One * m_scannerSvgRadius * 2.f;
		std::shared_ptr<Image> shape = std::make_shared<Image>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), L"scan_shape.png");
		m_group->addChild(shape);
		m_scannerImage = shape;
	}
	{ // ticks
		const float radiusLength = DirectX::XM_2PI * m_tickRadius; // circle perimeter length
		const float radLengthPerTick = ((m_tickFilled) / radiusLength) * DirectX::XM_2PI;
		const float radOffsetPerTick = ((m_tickFilled + m_tickEmpty) / radiusLength) * DirectX::XM_2PI;

		const size_t segmentCount = (size_t)std::ceil(DirectX::XM_PI / radOffsetPerTick);
		m_ticks.reserve(segmentCount);
		for (size_t i = 0; i < segmentCount; i++)
		{
			float v = DirectX::XM_PI + (float)i * radOffsetPerTick;
			float vNext = DirectX::XM_PI + (float)i * radOffsetPerTick + radLengthPerTick;
			float2 p = float2(cos(v), sin(v)) * m_tickRadius;
			float2 pNext = float2(cos(vNext), sin(vNext)) * m_tickRadius;
			float rot = atan((pNext.y - p.y) / (pNext.x - p.x));
			{ // background tick
				float2 pos(0, 0);
				float2 size(m_tickFilled, m_tickThickness);
				std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center));
				m_group->addChild(shape);
				shape->setTranslation(p);
				shape->setRotation(RadianToDegree(rot));
				shape->setSolidFillColor(m_backgroundTickColor_default);
				m_backgroundTicks.push_back(shape);
			}
			{ // front tick
				float2 pos(0, 0);
				float2 size(m_tickFilled, m_tickThickness);
				std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center));
				m_group->addChild(shape);
				shape->setTranslation(p);
				shape->setRotation(RadianToDegree(rot));
				shape->setSolidFillColor(m_tickColor_default);
				m_ticks.push_back(shape);
			}
		}
	}

}
