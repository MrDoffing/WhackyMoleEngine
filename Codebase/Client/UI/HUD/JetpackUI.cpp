#include "pch.h"
#include "JetpackUI.h"
#include "UIPalette.h"

void JetpackUI::draw(const D2D1::Matrix3x2F& transform)
{
	if (!m_enabled)
		return;

	m_group->render(transform);
}

void JetpackUI::updateSegments()
{
	float factor = m_normalizedJetpackCharge;
	factor *= SEGMENT_COUNT;

	for (size_t i = 0; i < SEGMENT_COUNT; i++)
	{
		std::shared_ptr<UIRectangle>& segment = m_segments[i];
		segment->getAbsolutePositon();
		float2 size(m_segmentWidth, 0.f);
		if (floor(factor) > i) {
			// full scale
			size.y = m_segmentHeight;
		}
		else if (floor(factor) < i) {
			// no scale
			size.y = 0.f;
		}
		else {
			// dynamic scale
			size.y = m_segmentHeight * (factor - floor(factor));
		}
		//size.y += 0.5f;
		segment->setGridPosition(GridPosition(float2(), size, HorAlign::Center, VerAlign::Bottom));
	}
}

void JetpackUI::updateBackgroundSegments()
{
	float factor = 1.f - m_flashTimer / m_flashDuration; // 0 -> 1
	float nrOfPulses = 3.f;
	float animated = -cos(factor * 3.1425f * 2.f * nrOfPulses) * 0.5f + 0.5f; // pulses
	for (size_t i = 0; i < m_backgroundSegments.size(); i++)
	{
		std::shared_ptr<UIRectangle>& background = m_backgroundSegments[i];
		float3 color = Lerp<float3>(m_backgroundColor, m_backgroundFlashColor, animated);
		background->setSolidFillColor(Color(color, Lerp<float>(0.f, m_opacity, 0.5f)));
	}
}

void JetpackUI::updateOpacity()
{
	for (size_t i = 0; i < m_recShapes.size(); i++)
	{
		std::shared_ptr<UIRectangle>& shape = m_recShapes[i];
		shape->getFillBrush().setOpacity(m_opacityInterpolation);
		shape->getOutlineBrush().setOpacity(m_opacityInterpolation);
	}
}

void JetpackUI::setCharge(float charge)
{
	m_enabled = true; // enabled UI

	if (m_normalizedJetpackCharge != charge) {
		m_normalizedJetpackCharge = Clamp<float>(charge, 0.f, 1.f);
		updateSegments();
		if (m_normalizedJetpackCharge == 0.f)
			m_flashTimer = m_flashDuration;
	}
	if (m_normalizedJetpackCharge != 1.f)
		m_hideTimer = m_hideDelayTime; // reset time if not full charge
}

void JetpackUI::update(double dt)
{
	if (!m_enabled)
		return;

	// update hide timer
	m_hideTimer = max(m_hideTimer - (float)dt, 0.f);
	// update flash
	m_flashTimer = max(m_flashTimer - (float)dt, 0.f);
	if (m_flashTimer > 0.f)
		updateBackgroundSegments();
	// update opacity
	float interpolationDuration = (m_hideTimer == 0.f ? -m_fadeOutDuration : m_fadeInDuration);
	float newInterpolation = Clamp<float>(m_opacityInterpolation + (float)dt / interpolationDuration, 0.f, 1.f);
	if (m_opacityInterpolation != newInterpolation) {
		m_opacityInterpolation = newInterpolation;
		updateOpacity();
	}
}

JetpackUI::JetpackUI()
{
	m_group = std::make_shared<UIGroup>();
	m_group->setGridPosition(GridPosition(float2(0, 0), float2(0, 0)));

	// fill bars
	float2 startPos(0, m_totalHeight / 2.f);
	float2 segmentPos = startPos;
	for (size_t i = 0; i < SEGMENT_COUNT; i++) {
		float skew = -(m_skewRange / 2.f) + m_skewStep / 2.f + m_skewStep * i;
		{ // background
			float2 size(m_segmentWidth, m_segmentHeight);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(float2(0, 0), size, HorAlign::Center, VerAlign::Bottom));
			m_group->addChild(shape);
			m_backgroundSegments[i] = shape;
			m_recShapes.push_back(shape);
			shape->setTranslation(segmentPos);
			shape->setSkew(-skew, 0.f);
			shape->setSolidOutline(UIPalette::Transparent, 0.f);
			shape->setSolidFillColor(Color(m_backgroundColor, Lerp<float>(0.f, m_opacity, 0.5f)));
		}
		{ // charge bars
			float2 size(m_segmentWidth, m_segmentHeight);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(float2(0, 0), size, HorAlign::Center, VerAlign::Bottom));
			m_group->addChild(shape);
			m_segments[i] = shape;
			m_recShapes.push_back(shape);
			shape->setTranslation(segmentPos);
			shape->setSkew(-skew, 0.f);
			float3 fillColor = Lerp<float3>(m_bottomFillColor, m_topFillColor, (float)(i / (SEGMENT_COUNT / SEGMENT_COLOR_COUNT)) / (SEGMENT_COLOR_COUNT - 1));
			shape->setSolidOutline(UIPalette::Transparent, 0.f);
			shape->setSolidFillColor(Color(fillColor, Lerp<float>(m_opacity, 1.f, 0.5f)));
		}
		segmentPos += float2(sin(skew * (DirectX::XM_PI / 180.f)) * m_segmentHeight, -m_segmentHeight);
	}
	// outlines
	segmentPos = startPos;
	for (size_t i = 0; i < SEGMENT_COUNT; i++) {
		float skew = -(m_skewRange / 2.f) + m_skewStep / 2.f + m_skewStep * i;
		{ // left outline
			float2 size = float2(3.f, m_segmentHeight);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(float2(0, 0), size, HorAlign::Center, VerAlign::Bottom));
			m_group->addChild(shape);
			m_recShapes.push_back(shape);
			shape->setTranslation(segmentPos + float2(-10.f, 0.f));
			shape->setSkew(-skew, 0.f);
			shape->setSolidOutline(UIPalette::Transparent, 0.f);
			shape->setSolidFillColor(Color(float3(1, 1, 1), m_opacity));
		}
		{ // right outline
			float2 size = float2(3.f, m_segmentHeight);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(float2(0, 0), size, HorAlign::Center, VerAlign::Bottom));
			m_group->addChild(shape);
			m_recShapes.push_back(shape);
			shape->setTranslation(segmentPos + float2(10.f, 0.f));
			shape->setSkew(-skew, 0.f);
			shape->setSolidOutline(UIPalette::Transparent, 0.f);
			shape->setSolidFillColor(Color(float3(1, 1, 1), m_opacity));
		}
		segmentPos += float2(sin(skew * (DirectX::XM_PI / 180.f)) * m_segmentHeight, -m_segmentHeight);
	}
	// DEBUG: shows center of widget
	//std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(float2(0, 0), float2(10, 10), HorAlign::Center, VerAlign::Center));
	//m_group->addChild(shape);

	updateSegments();
	updateBackgroundSegments();
	updateOpacity();

	UINode::addChild(m_group);
}
