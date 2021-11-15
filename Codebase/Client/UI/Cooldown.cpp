#include "pch.h"
#include "Cooldown.h"

void Cooldown::scale()
{
	// Will be scaled later
}

void Cooldown::update()
{
	// Will be updated later
}

void Cooldown::draw()
{
	// Draw icon background
	this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_position, this->m_brush.Get());

	// Draw the svg icon
	this->m_icon.draw();

	// Draw current cooldown on top of icon
	this->setBrush(m_cooldownColor.m_color, m_cooldownColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_cooldown, this->m_brush.Get());

	// Only draw the charges the user has left
	this->setBrush(m_chargeColor.m_color, m_chargeColor.m_opacity);
	for (size_t i = 0; i < this->m_chargesLeft; i++)
	{
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_charges[i], this->m_brush.Get());
	}
}

Cooldown::Cooldown(GridPosition position, std::wstring svgFile) noexcept
{
	this->m_gridPosition = position;
	this->m_position = this->m_gridPosition.getPosition();
	this->m_cooldown = this->m_position;

	this->m_icon = SVGLoader(position, svgFile);
	//this->m_icon.setSkew(0.0f, 5.0f);
	this->m_chargeDistance = 5.0f;

	this->m_backgroundColor = Color(0x2e222f, 0.5f);
	this->m_cooldownColor = Color(0xb33831, 0.75f);
	this->m_chargeColor = Color(0xffffff, 0.25f);
}

void Cooldown::setChargeAmount(int amount)
{
	// Clear vector in case it is not already empty
	if (!m_charges.empty()) 
	{
		m_charges.clear();
	}
	this->m_chargesLeft = amount;

	//We expect three charges to fit in on the side so we calculate for that
	float size = (this->m_gridPosition.getAbsolutePosition().m_width - m_chargeDistance*2.0f) / 3.0f;
	float column = 0.0f;
	float row = 0.0f;

	for (size_t i = 0; i < amount; i++)
	{
		if (i % 3 == 0) 
		{
			column++;
			row = 0.0f;
		}

		float right = this->m_gridPosition.getAbsolutePosition().m_left  + size - column * (size + m_chargeDistance);
		float left = right - size;
		float top = this->m_gridPosition.getAbsolutePosition().m_top + row * (size + m_chargeDistance);
		float bottom = top + size;
		row++;

		m_charges.push_back(D2D1::RectF(left, top, right, bottom));
	}
}

void Cooldown::updateChargeFeedback(int amount)
{
	this->m_chargesLeft = amount;
}

void Cooldown::updateCooldown(float percentage)
{
	float height = this->m_gridPosition.getAbsolutePosition().m_height * percentage;
	this->m_cooldown = D2D1::RectF(
		this->m_position.left,
		this->m_position.bottom - height,
		this->m_position.right,
		this->m_position.bottom
	);
}
