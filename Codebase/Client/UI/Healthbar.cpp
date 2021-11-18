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
		this->m_heatlhBar.right - (this->m_barWidth * this->m_currentPercentage),
		this->m_heatlhBar.top,
		this->m_heatlhBar.right,
		this->m_heatlhBar.bottom);
}

Healthbar::Healthbar(GridPosition position, float maxHealth) noexcept
{
	// Set the health bar
	this->m_gridPosition = position;
	this->m_heatlhBar = this->m_gridPosition.getPosition();
	this->m_health = this->m_heatlhBar;

	// Set the logic
	this->m_maxHealth = maxHealth;
	this->m_currentHealth = this->m_maxHealth;
	this->m_currentPercentage = 1.0f;
	this->m_barWidth = this->m_heatlhBar.right - this->m_heatlhBar.left;

	// Set color
	this->m_healthColor.m_color = 0xae2334;
	this->m_healthColor.m_opacity = 1.0f;

	this->m_barColor.m_color = 0xffffff;
	this->m_barColor.m_opacity = 1.0f;
}

void Healthbar::setCurrentHealth(float currentHealth, float maxHealth)
{
	this->m_currentHealth = currentHealth;
	this->m_maxHealth = maxHealth;
	this->updateHealth();
}

void Healthbar::scale()
{
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->update();
}

void Healthbar::update()
{
	this->m_heatlhBar = this->m_gridPosition.getPosition();
	this->m_health = D2D1::RectF(
		this->m_heatlhBar.left,
		this->m_heatlhBar.top,
		this->m_heatlhBar.left + (this->m_barWidth * this->m_currentPercentage),
		this->m_heatlhBar.bottom);
}

void Healthbar::draw()
{
	this->setBrush(m_barColor.m_color, 0.5f);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_heatlhBar, m_brush.Get());

	this->setBrush(m_healthColor.m_color, m_healthColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_health, m_brush.Get());

	this->setBrush(m_barColor.m_color, m_barColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->DrawRectangle(this->m_heatlhBar, m_brush.Get(), 4.0f);
}