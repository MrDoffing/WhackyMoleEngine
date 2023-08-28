#include "pch.h"
#include "PowerupSlots.h"
#include "Controls.h"

void PowerupSlots::draw(const D2D1::Matrix3x2F& transform)
{
	PowerupType firstPowerup = (PowerupType)(m_powerups.size() > 0 ? m_powerups[0] : -1);
	PowerupType secondPowerup = (PowerupType)(m_powerups.size() > 1 ? m_powerups[1] : -1);

	float r_main = m_radius; // main circle
	float r_sub = m_radius * 0.5f; // sub circles

	drawSlot(D2D1::Matrix3x2F::Translation(0, 0) * transform, r_main, firstPowerup);

	float sum_r = r_main + r_sub; // distance between spheres
	float diff_y = r_main - r_sub; // y-axis distance between spheres
	float offset_x = sqrt(sum_r * sum_r - diff_y * diff_y); //  x^2 + y^2 = r^2 => sqrt(r^2 - y^2) (pythogoras sats)
	float offset_y = -r_main + r_sub; // spheres shall align at the bottom line

	drawSlot(D2D1::Matrix3x2F::Translation(offset_x, offset_y) * transform, r_sub, secondPowerup);

	//m_text.render(transform);
	m_buttonText.render(transform);
}

void PowerupSlots::drawSlot(const D2D1::Matrix3x2F& transform, float radius, PowerupType type)
{
	Graphics2D::SetTransform(transform);

	// fill
	DynamicBrush& brush = (type == -1 ? m_emptyBackgroundBrush : m_backgroundBrushes[type]);
	brush.setRadialGradientRadius(float2(1, 1) * radius);
	Graphics2D::FillEllipse(
		D2D1::Ellipse(D2D1::Point2F(0, 0), radius, radius),
		brush.getBrush());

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


	Color backgroundColors[PowerupType::LENGTH]{
		Color(0xCE2029, 1.f), // Cluster (red)
		Color(0xFF4F00, 1.f), // Quick Pick (orange)
		Color(0x228B22, 1.f), // Quick Grapple (green)
		Color(0x1F75FE, 1.f)  // Heat Scanner (blue)
	};
	for (size_t i = 0; i < m_backgroundBrushes.size(); i++) {
		Color innerCol = Color(backgroundColors[i].getRGB() * 0.33f, 0.75f);
		Color outerCol = Color(backgroundColors[i].getRGB(), 0.75f);
		m_backgroundBrushes[i].createRadialGradient(float2(0, 0), float2(1, 1) * m_radius, float2(0, 0), innerCol, outerCol);
	}
	m_emptyBackgroundBrush.createRadialGradient(float2(0, 0), float2(1, 1) * m_radius, float2(0, 0), Color(0x333333, 0.75f), Color(0x111111, 0.75f));

	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_text = Text(GridPosition(float2(), float2(250, 30), HorAlign::Left, VerAlign::Bottom), textFormat, L"Powerup Slots");
	m_text.setTranslation(-m_radius * 2 - 10, -m_radius - 10);

	std::shared_ptr<TextFormat> helpFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	std::wstring buttonHelperString = Controls::getInstance()->getKeyboardString(Controls::ControlFunction::ACTIVATEPOWERUP);
	m_buttonText = Text(GridPosition(float2(), float2(250, 30), HorAlign::Center, VerAlign::Center), helpFormat, buttonHelperString);
	float helpTextRad = DegreeToRadian(-180);
	float2 helpTextOffset = float2(cos(helpTextRad), sin(helpTextRad)) * (m_radius + 25);
	m_buttonText.setTranslation(helpTextOffset);
}

void PowerupSlots::pushPowerup(PowerupType type)
{
	m_powerups.push_back(type);
}

void PowerupSlots::popPowerup()
{
	m_powerups.erase(m_powerups.begin());
}
