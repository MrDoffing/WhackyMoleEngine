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
	this->m_health = D2D1::RoundedRect(D2D1::RectF(
		this->m_bar.rect.left,
		this->m_bar.rect.top,
		this->m_bar.rect.left + (this->m_barWidth * this->m_currentPercentage),
		this->m_bar.rect.bottom),
		2.5f * this->m_currentScale,
		2.5f * this->m_currentScale
	);
}

Healthbar::Healthbar(GridPosition position, float currentHealth, float maxHealth) noexcept
{
	this->m_gridPosition = position;
	this->m_bar = D2D1::RoundedRect(this->m_gridPosition.getPosition(), 2.5f * this->m_currentScale, 2.5f * this->m_currentScale);

	this->m_currentHealth = currentHealth;
	this->m_maxHealth = maxHealth;
	this->m_currentPercentage = this->m_currentHealth / this->m_maxHealth;
	this->m_barWidth = this->m_bar.rect.right - this->m_bar.rect.left;

	this->m_health = D2D1::RoundedRect(D2D1::RectF(
		this->m_bar.rect.left,
		this->m_bar.rect.top,
		this->m_bar.rect.left + (this->m_barWidth * this->m_currentPercentage),
		this->m_bar.rect.bottom),
		2.5f * this->m_currentScale,
		2.5f * this->m_currentScale
	);

	this->m_healthColor.m_color = 0xae2334;
	this->m_healthColor.m_opacity = 1.0f;

	this->m_barColor.m_color = 0xffffff;
	this->m_barColor.m_opacity = 1.0f;

	this->m_emptyBarColor.m_color = 0x3e3546;
	this->m_emptyBarColor.m_opacity = 0.5f;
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
	this->m_bar = D2D1::RoundedRect(this->m_gridPosition.getPosition(), 2.5f * this->m_currentScale, 2.5f * this->m_currentScale);
	this->m_health = D2D1::RoundedRect(D2D1::RectF(
		this->m_bar.rect.left,
		this->m_bar.rect.top,
		this->m_bar.rect.left + (this->m_barWidth * this->m_currentPercentage),
		this->m_bar.rect.bottom),
		2.5f * this->m_currentScale,
		2.5f * this->m_currentScale
	);
}

void Healthbar::render()
{
	this->updateBrush(m_emptyBarColor.m_color, m_emptyBarColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRoundedRectangle(this->m_bar, m_brush.Get());

	this->updateBrush(m_healthColor.m_color, m_healthColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRoundedRectangle(this->m_health, m_brush.Get());

	//this->updateBrush(0xea4f36, m_barColor.m_opacity);
	//Graphics::getInstance()->get2DRenderTarget()->DrawRoundedRectangle(this->m_health, m_brush.Get(), 3.0f);

	//this->updateBrush(m_barColor.m_color, m_barColor.m_opacity);
	//Graphics::getInstance()->get2DRenderTarget()->DrawRoundedRectangle(this->m_bar, m_brush.Get(), 3.0f);

	this->updateBrush(0xffffff, m_barColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->DrawRoundedRectangle(this->m_bar, m_brush.Get(), 0.5f);
}
