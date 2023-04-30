#include "pch.h"
#include "Healthbar.h"

void Healthbar::updateHealth()
{
	this->m_currentPercentage = this->m_currentHealth / this->m_maxHealth;
	if (this->m_currentPercentage < 0.0f)
	{
		this->m_currentPercentage = 0.0f;
	}
	else if (this->m_currentPercentage > 1.0f)
	{
		this->m_currentPercentage = 1.0f;
	}
	this->m_health = D2D1::RectF(
		this->m_healthBar.right - (this->m_barWidth * this->m_currentPercentage),
		this->m_healthBar.top,
		this->m_healthBar.right,
		this->m_healthBar.bottom);

	this->m_oldHealth = D2D1::RectF(
		this->m_healthBar.right - (this->m_barWidth * this->m_currentPercentage),
		this->m_healthBar.top,
		this->m_healthBar.right,
		this->m_healthBar.bottom);
}

Healthbar::Healthbar(GridPosition position, float maxHealth) noexcept
{
	// Set the health bar
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 25.0f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);

	this->m_gridPosition = position;
	this->m_healthBar = this->m_gridPosition.getPosition();
	this->m_health = this->m_healthBar;
	this->m_oldHealth = this->m_health;

	this->m_offset = 5.0f;
	this->m_barSize = 5.0f;

	this->m_healthStatus = Text(
		GridPosition(
			this->m_healthBar.left,
			this->m_healthBar.top,
			this->m_healthBar.right - this->m_offset,
			this->m_healthBar.bottom),
		textFormat,
		std::to_wstring((int)maxHealth) + L" / " + std::to_wstring((int)maxHealth)
	);
	this->m_healthStatus.setColor(0xffffff, 1.0f);

	this->m_topBar = D2D1::RectF(
		this->m_healthBar.left,
		this->m_healthBar.top - this->m_offset - this->m_barSize,
		this->m_healthBar.right,
		this->m_healthBar.top - this->m_offset);

	this->m_bottomBar = D2D1::RectF(
		this->m_healthBar.left,
		this->m_healthBar.bottom + this->m_offset + this->m_barSize,
		this->m_healthBar.right,
		this->m_healthBar.bottom + this->m_offset);

	// Set the logic
	this->m_maxHealth = maxHealth;
	this->m_currentHealth = this->m_maxHealth;
	this->m_damageStart = this->m_currentHealth;
	this->m_currentPercentage = 1.0f;
	this->m_barWidth = this->m_healthBar.right - this->m_healthBar.left;

	// Set color
	this->m_healthColor.m_color = 0xae2334;
	this->m_healthColor.m_opacity = 1.0f;

	this->m_barColor.m_color = 0xffffff;
	this->m_barColor.m_opacity = 1.0f;

	this->m_backgroundColor.m_color = 0x2e222f;
	this->m_backgroundColor.m_opacity = 0.5f;
}

void Healthbar::setCurrentHealth(float currentHealth, float maxHealth)
{
	if (currentHealth < m_currentHealth && m_timer <= 0.0f)
	{
		m_damageStart = m_currentHealth;
		m_startTimer = true;
		m_timer = 0.0;
	}

	this->m_currentHealth = currentHealth;
	this->m_maxHealth = maxHealth;
	this->m_healthStatus.setText(std::to_wstring((int)this->m_currentHealth) + L" / " + std::to_wstring((int)this->m_maxHealth));
	this->updateHealth();
}

void Healthbar::updateAnimation(double dt)
{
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

	this->m_oldHealth = this->m_oldHealth = D2D1::RectF(
		this->m_healthBar.right - (this->m_barWidth * this->m_damageStart / this->m_maxHealth),
		this->m_healthBar.top,
		this->m_healthBar.right,
		this->m_healthBar.bottom);
}

void Healthbar::scale()
{
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->update();
}

void Healthbar::update()
{
	this->m_healthBar = this->m_gridPosition.getPosition();

	this->m_health = D2D1::RectF(
		this->m_healthBar.left,
		this->m_healthBar.top,
		this->m_healthBar.left + (this->m_barWidth * this->m_currentPercentage),
		this->m_healthBar.bottom);

	this->m_healthStatus.setAbsolutePosition(
		this->m_healthBar.left,
		this->m_healthBar.right - this->m_offset,
		this->m_healthBar.top,
		this->m_healthBar.bottom);

	this->m_topBar = D2D1::RectF(
		this->m_healthBar.left,
		this->m_healthBar.top - this->m_offset - this->m_barSize,
		this->m_healthBar.right,
		this->m_healthBar.top - this->m_offset);

	this->m_bottomBar = D2D1::RectF(
		this->m_healthBar.left,
		this->m_healthBar.bottom + this->m_offset + this->m_barSize,
		this->m_healthBar.right,
		this->m_healthBar.bottom + this->m_offset);
}

void Healthbar::draw(const D2D1::Matrix3x2F& transform)
{
	Graphics2D::SetTransform(transform);

	this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
	Graphics2D::FillRectangle(this->m_healthBar, m_brush.Get());

	this->setBrush(0xe83b3b, m_barColor.m_opacity);
	//Graphics2D::DrawRectangle(this->m_oldHealth, m_brush.Get(), 3.0f);

	//this->setBrush(0xcdab90, 0.9f);
	this->setBrush(0xe83b3b, float(0.3 + 0.1 * sin(m_timer * 10.0)));
	Graphics2D::FillRectangle(this->m_oldHealth, m_brush.Get());

	this->setBrush(m_healthColor.m_color, m_healthColor.m_opacity);
	Graphics2D::FillRectangle(this->m_health, m_brush.Get());

	this->m_healthStatus.render(transform);

	Graphics2D::SetTransform(transform);

	this->setBrush(m_barColor.m_color, m_barColor.m_opacity);
	Graphics2D::FillRectangle(this->m_topBar, m_brush.Get());

	this->setBrush(m_barColor.m_color, m_barColor.m_opacity);
	Graphics2D::FillRectangle(this->m_bottomBar, m_brush.Get());
}
