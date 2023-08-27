#include "pch.h"
#include "PowerupSlots.h"

void PowerupSlots::draw(const D2D1::Matrix3x2F& transform)
{
	PowerupType firstPowerup = (PowerupType)(m_powerups.size() > 0 ? m_powerups[0] : -1);
	PowerupType secondPowerup = (PowerupType)(m_powerups.size() > 1 ? m_powerups[1] : -1);

	drawSlot(D2D1::Matrix3x2F::Translation(0, 0) * transform, m_radius, firstPowerup);
	float2 offset = float2(-1, -0.35f);
	offset.Normalize();
	offset *= m_radius + m_radius * 0.5f;
	drawSlot(D2D1::Matrix3x2F::Translation(offset.x, offset.y) * transform, m_radius * 0.5f, secondPowerup);

	m_text.render(transform);
}

void PowerupSlots::drawSlot(const D2D1::Matrix3x2F& transform, float radius, PowerupType type)
{
	Graphics2D::SetTransform(transform);

	// fill
	m_radialBrush.setRadialGradientRadius(float2(1, 1) * radius);
	Graphics2D::FillEllipse(
		D2D1::Ellipse(D2D1::Point2F(0, 0), radius, radius),
		m_radialBrush.getBrush());

	// outline
	float outlineThickness = 4.f;
	Color strokeColor(0xffffff, 1.f);
	UIComponent::setBrush(strokeColor);
	Graphics2D::DrawEllipse(
		D2D1::Ellipse(D2D1::Point2F(0, 0), radius, radius),
		m_brush.Get(), outlineThickness);

	Graphics2D::SetTransform(D2D1::Matrix3x2F::Identity());

	if (type != -1) {
		float scale = radius / m_radius;
		m_powerupSymbols[type].render(D2D1::Matrix3x2F::Scale(D2D1::SizeF(scale, scale)) * transform);
	}
}

PowerupSlots::PowerupSlots()
{
	float size = m_radius * 1.5f;
	m_powerupSymbols[(int)PowerupType::Cluster] = SVGLoader(GridPosition(float2(), float2(1, 1) * size), L"clusterBombs.svg");
	m_powerupSymbols[(int)PowerupType::FastPick] = SVGLoader(GridPosition(float2(), float2(1, 1) * size), L"pickaxeSpeed.svg");
	m_powerupSymbols[(int)PowerupType::QuickGrapple] = SVGLoader(GridPosition(float2(), float2(1, 1) * size), L"grappleInfinity.svg");
	m_powerupSymbols[(int)PowerupType::EnemyOnScanner] = SVGLoader(GridPosition(float2(), float2(1, 1) * size), L"scan.svg");

	m_radialBrush.createRadialGradient(float2(0, 0), float2(1, 1) * m_radius, float2(0, 0), Color(0x333333, 0.75f), Color(0x111111, 0.75f));

	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_text = Text(GridPosition(float2(), float2(250, 30), HorAlign::Left, VerAlign::Bottom), textFormat, L"Powerup Slots");
	m_text.setTranslation(-m_radius * 2 - 10, -m_radius - 10);
}

void PowerupSlots::pushPowerup(PowerupType type)
{
	m_powerups.push_back(type);
}

void PowerupSlots::popPowerup()
{
	m_powerups.erase(m_powerups.begin());
}
