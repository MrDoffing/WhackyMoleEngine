#include "pch.h"
#include "Healthbar.h"

void Healthbar::updateHealth()
{
	m_currentPercentage = Clamp(m_currentHealth / m_maxHealth, 0.f, 1.f);

	m_health = D2D1::RectF(
		m_healthBar.right - (m_barWidth * m_currentPercentage),
		m_healthBar.top,
		m_healthBar.right,
		m_healthBar.bottom);

	m_oldHealth = D2D1::RectF(
		m_healthBar.right - (m_barWidth * m_currentPercentage),
		m_healthBar.top,
		m_healthBar.right,
		m_healthBar.bottom);
}

Healthbar::Healthbar(GridPosition position, float maxHealth) noexcept
{
	// Set the health bar
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 25.0f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);

	m_gridPosition = position;

	m_offset = 5.0f;
	m_barSize = 5.0f;

	update();

	m_healthText = Text(
		GridPosition(
			m_healthBar.left,
			m_healthBar.top,
			m_healthBar.right - m_offset,
			m_healthBar.bottom),
		textFormat,
		std::to_wstring((int)maxHealth) + L" / " + std::to_wstring((int)maxHealth)
	);
	m_healthText.setColor(0xffffff, 1.0f);

	// Set the logic
	m_maxHealth = maxHealth;
	m_currentHealth = m_maxHealth;
	m_damageStart = m_currentHealth;
	m_currentPercentage = 1.0f;
	m_barWidth = m_healthBar.right - m_healthBar.left;

	// Set color
	m_healthColor.m_color = 0xae2334;
	m_healthColor.m_opacity = 1.0f;

	m_barColor.m_color = 0xffffff;
	m_barColor.m_opacity = 1.0f;

	m_backgroundColor.m_color = 0x2e222f;
	m_backgroundColor.m_opacity = 0.5f;

	m_regenBarColor.m_color = 0xe6b400;
	m_regenBarColor.m_opacity = 1.f;
}

void Healthbar::setCurrentHealth(float currentHealth, float maxHealth)
{
	if (currentHealth <= 0.f)
	{
		onDeath();
	}
	else if (currentHealth < m_currentHealth)
	{
		onTakeDamage();
	}
	else if (currentHealth >= m_maxHealth)
	{
		onFullHealth();
	}

	m_currentHealth = currentHealth;
	m_maxHealth = maxHealth;
	m_healthText.setText(std::to_wstring((int)m_currentHealth) + L" / " + std::to_wstring((int)m_maxHealth));
	updateHealth();
}

void Healthbar::onTakeDamage()
{
	m_regenTimer = m_regenCooldown;	

	if (m_timer <= 0.0f)
	{
		m_damageStart = m_currentHealth;
		m_startTimer = true;
		m_timer = 0.0;
	}
}

void Healthbar::onFullHealth()
{
	m_regenTimer = 0.0;
}

void Healthbar::onDeath()
{
	m_regenTimer = 0.0;
}

void Healthbar::updateAnimation(double dt)
{
	// Damage fade
	if (m_startTimer)
		m_timer += dt;

	if (m_timer > 1.0)
		m_damageStart = m_damageStart - 75.0f * float(dt);

	if (m_damageStart <= m_currentHealth)
	{
		m_damageStart = m_currentHealth;

		m_timer = 0.0;
		m_startTimer = false;
	}

	m_oldHealth = D2D1::RectF(
		m_healthBar.right - (m_barWidth * m_damageStart / m_maxHealth),
		m_healthBar.top,
		m_healthBar.right,
		m_healthBar.bottom);

	// Regen cooldown
	if (m_currentPercentage < 1.f)
	{
		m_regenTimer -= dt;
		m_regenBar.left = Lerp(m_bottomBar.right, m_bottomBar.left, float(m_regenTimer / m_regenCooldown));
	}
}

void Healthbar::scale()
{
	m_gridPosition.scaleWidget(m_currentScale);
	update();
}

void Healthbar::update()
{
	m_healthBar = m_gridPosition.getPosition();

	m_health = D2D1::RectF(
		m_healthBar.left,
		m_healthBar.top,
		m_healthBar.left + (m_barWidth * m_currentPercentage),
		m_healthBar.bottom);

	m_healthText.setAbsolutePosition(
		m_healthBar.left,
		m_healthBar.right - m_offset,
		m_healthBar.top,
		m_healthBar.bottom);

	m_topBar = D2D1::RectF(
		m_healthBar.left,
		m_healthBar.top - m_offset - m_barSize,
		m_healthBar.right,
		m_healthBar.top - m_offset);

	m_bottomBar = D2D1::RectF(
		m_healthBar.left,
		m_healthBar.bottom + m_offset + m_barSize,
		m_healthBar.right,
		m_healthBar.bottom + m_offset);

	m_regenBar = D2D1::RectF(
		m_healthBar.right,
		m_healthBar.bottom + m_offset + m_barSize * 2,
		m_healthBar.right,
		m_healthBar.bottom + m_offset);

	updateAnimation(0);
}

void Healthbar::draw(const D2D1::Matrix3x2F& transform)
{
	Graphics2D::SetTransform(transform);

	setBrush(m_backgroundColor);
	Graphics2D::FillRectangle(m_healthBar, m_brush.Get());

	//setBrush(0xe83b3b, m_barColor.m_opacity);
	//Graphics2D::DrawRectangle(m_oldHealth, m_brush.Get(), 3.0f);

	//setBrush(0xcdab90, 0.9f);
	setBrush(0xe83b3b, float(0.3 + 0.1 * sin(m_timer * 10.0)));
	Graphics2D::FillRectangle(m_oldHealth, m_brush.Get());

	setBrush(m_healthColor);
	Graphics2D::FillRectangle(m_health, m_brush.Get());

	m_healthText.render(transform);

	Graphics2D::SetTransform(transform);

	setBrush(m_barColor.m_color);
	Graphics2D::FillRectangle(m_topBar, m_brush.Get());

	setBrush(m_barColor.m_color);
	Graphics2D::FillRectangle(m_bottomBar, m_brush.Get());

	if (m_regenTimer > 0.f)
	{
		setBrush(m_regenBarColor);
		Graphics2D::FillRectangle(m_regenBar, m_brush.Get());
	}
}
