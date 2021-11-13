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
}

Cooldown::Cooldown(GridPosition position, std::wstring svgFile) noexcept
{
	this->m_gridPosition = position;
	this->m_icon = SVGLoader(position, svgFile);
	this->m_position = this->m_gridPosition.getPosition();
	this->m_cooldown = this->m_position;

	this->m_chargeDistance = 2.0f;
}

void Cooldown::changeChargeAmount(int amount)
{
	// Clear vector in case it is not already empty
	if (!m_charges.empty()) 
	{
		m_charges.clear();
	}

	//We expect three charges to fit in on the side so we calculate for that
	float size = (this->m_gridPosition.getAbsolutePosition().m_width - m_chargeDistance*2.0f) / 3.0f;
	for (size_t i = 0; i < amount; i++)
	{
		float right = this->m_gridPosition.getAbsolutePosition().m_left - m_chargeDistance;
		float left = right - size;
		float top = this->m_gridPosition.getAbsolutePosition().m_top;
		float bottom = top + size;
		if (i % 3 == 0) 
		{

		}
		else
		{
			top = this->m_gridPosition.getAbsolutePosition().m_top + m_chargeDistance;
		}
		m_charges.push_back(D2D1::RectF(left, top, right, bottom));
	}
}

void Cooldown::updateChargeFeedback(int amount)
{
	this->m_chargesLeft = amount;
}

void Cooldown::updateFeedback(float percentage)
{
}
