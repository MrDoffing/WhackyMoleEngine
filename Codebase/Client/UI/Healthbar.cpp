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
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 25.0f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);

	this->m_gridPosition = position;
	this->m_heatlhBar = this->m_gridPosition.getPosition();
	this->m_health = this->m_heatlhBar;

	this->m_offset = 5.0f;
	this->m_barSize = 5.0f;

	this->m_healthStatus = Text(
		GridPosition(
			this->m_heatlhBar.left, 
			this->m_heatlhBar.right - this->m_offset,
			this->m_heatlhBar.top, 
			this->m_heatlhBar.bottom), 
		textFormat, 
		std::to_wstring((int)maxHealth) + L" / " + std::to_wstring((int)maxHealth)
	);
	this->m_healthStatus.setColor(0xffffff, 1.0f);

	this->m_topBar = D2D1::RectF(
		this->m_heatlhBar.left,
		this->m_heatlhBar.top - this->m_offset - this->m_barSize,
		this->m_heatlhBar.right,
		this->m_heatlhBar.top - this->m_offset);

	this->m_bottomBar = D2D1::RectF(
		this->m_heatlhBar.left,
		this->m_heatlhBar.bottom + this->m_offset + this->m_barSize,
		this->m_heatlhBar.right,
		this->m_heatlhBar.bottom + this->m_offset);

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

	this->m_backgroundColor.m_color = 0x2e222f;
	this->m_backgroundColor.m_opacity = 0.5f;
}

void Healthbar::setCurrentHealth(float currentHealth, float maxHealth)
{
	this->m_currentHealth = currentHealth;
	this->m_maxHealth = maxHealth;
	this->m_healthStatus.setText(std::to_wstring((int)this->m_currentHealth) + L" / " + std::to_wstring((int)this->m_maxHealth));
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

	this->m_healthStatus.setAbsolutePosition(
		this->m_heatlhBar.left,
		this->m_heatlhBar.right - this->m_offset,
		this->m_heatlhBar.top,
		this->m_heatlhBar.bottom);

	this->m_topBar = D2D1::RectF(
		this->m_heatlhBar.left,
		this->m_heatlhBar.top - this->m_offset - this->m_barSize,
		this->m_heatlhBar.right,
		this->m_heatlhBar.top - this->m_offset);

	this->m_bottomBar = D2D1::RectF(
		this->m_heatlhBar.left,
		this->m_heatlhBar.bottom + this->m_offset + this->m_barSize,
		this->m_heatlhBar.right,
		this->m_heatlhBar.bottom + this->m_offset);
}

void Healthbar::draw()
{
	this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_heatlhBar, m_brush.Get());

	this->setBrush(0xe83b3b, m_barColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->DrawRectangle(this->m_health, m_brush.Get(), 2.0f);

	this->setBrush(m_healthColor.m_color, m_healthColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_health, m_brush.Get());

	this->m_healthStatus.draw();

	this->setBrush(m_barColor.m_color, m_barColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_topBar, m_brush.Get());

	this->setBrush(m_barColor.m_color, m_barColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_bottomBar, m_brush.Get());

	//this->setBrush(m_barColor.m_color, m_barColor.m_opacity);
	//Graphics::getInstance()->get2DdeviceContext()->DrawRectangle(this->m_heatlhBar, m_brush.Get(), 4.0f);
}