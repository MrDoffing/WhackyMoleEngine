#include "pch.h"
#include "Healthbar.h"

Healthbar::Healthbar(GridPosition position, float currentHealth, float maxHealth) noexcept
{
	this->m_currentHealth = currentHealth;
	this->m_maxHealth = maxHealth;
	this->m_currentPercentage = this->m_currentHealth / this->m_maxHealth;

	this->m_gridPosition = position;
	this->m_bar = D2D1::RoundedRect(this->m_gridPosition.getPosition(), 5.0f * this->m_currentScale, 5.0f * this->m_currentScale);
	this->m_barWidth = this->m_bar.rect.right - this->m_bar.rect.left;
	this->m_health = this->m_bar;

	this->m_healthColor.m_color = 0xb33831;
	this->m_healthColor.m_opacity = 1.0f;

	this->m_barColor.m_color = 0xc7dcd0;
	this->m_barColor.m_opacity = 1.0f;

	this->m_emptyBarColor.m_color = 0x7f708a;
	this->m_emptyBarColor.m_opacity = 1.0f;
}

void Healthbar::scale()
{
}

void Healthbar::update()
{
}

void Healthbar::render()
{
	this->updateBrush(m_emptyBarColor.m_color, m_emptyBarColor.m_opacity);
	Graphics::getInstance()->get2DRenderTarget()->FillRoundedRectangle(this->m_bar, m_brush.Get());

	this->updateBrush(m_healthColor.m_color, m_healthColor.m_opacity);
	Graphics::getInstance()->get2DRenderTarget()->FillRoundedRectangle(this->m_health, m_brush.Get());

	this->updateBrush(m_barColor.m_color, m_barColor.m_opacity);
	Graphics::getInstance()->get2DRenderTarget()->DrawRoundedRectangle(this->m_bar, m_brush.Get(), 2.0f);
}
