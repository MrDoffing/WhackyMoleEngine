#include "pch.h"
#include "Cooldown.h"
#include "Graphics2D.h"

void Cooldown::scale()
{
	// Will be scaled later
}

void Cooldown::update()
{
	this->m_position = this->m_gridPosition.getPosition();
	float left = this->m_gridPosition.getAbsolutePosition().m_center.x - this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;
	float top = this->m_gridPosition.getAbsolutePosition().m_center.y - this->m_gridPosition.getAbsolutePosition().m_height * 0.5f;
	this->m_icon.setTranslation(left, top);

	this->m_cooldown = D2D1::RectF(
		this->m_position.left,
		this->m_position.bottom - this->m_cooldownSize,
		this->m_position.right,
		this->m_position.bottom
	);
	this->setChargeAmount((int)this->m_charges.size());
}

void Cooldown::draw(const D2D1::Matrix3x2F& transform)
{
	Graphics2D::SetTransform(transform);

	// Draw icon background
	this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
	Graphics2D::FillRectangle(this->m_position, this->m_brush.Get());

	// Draw a outline
	this->setBrush(m_outlineColor.m_color, m_outlineColor.m_opacity);
	Graphics2D::DrawRectangle(this->m_position, this->m_brush.Get(), this->m_outlineSize);

	this->m_icon.render(transform);

	this->drawFeedback(transform);
}

void Cooldown::drawFeedback(const D2D1::Matrix3x2F& transform)
{
	Graphics2D::SetTransform(transform);

	// Draw current cooldown on top of icon
	this->setBrush(m_cooldownColor.m_color, m_cooldownColor.m_opacity);
	Graphics2D::FillRectangle(this->m_cooldown, this->m_brush.Get());

	this->setBrush(m_cooldownColor.m_color, m_cooldownColor.m_opacity);
	Graphics2D::DrawRectangle(this->m_cooldown, this->m_brush.Get(), this->m_outlineSize);

	// Draw a outline for style
	this->setBrush(m_outlineColor.m_color, m_outlineColor.m_opacity);
	Graphics2D::DrawRectangle(this->m_position, this->m_brush.Get(), this->m_outlineSize);

	// Only draw the charges the user has left
	this->setBrush(m_chargeColor.m_color, m_chargeColor.m_opacity);
	for (size_t i = 0; i < this->m_chargesLeft; i++)
	{
		Graphics2D::FillRectangle(m_charges[i], this->m_brush.Get());
		Graphics2D::DrawRectangle(m_charges[i], this->m_brush.Get(), this->m_outlineSize * 0.5f);
	}

	// Draw outline as well on the charges witch has been already used
	for (size_t i = this->m_chargesLeft; i < this->m_charges.size(); i++)
	{
		Graphics2D::DrawRectangle(m_charges[i], this->m_brush.Get(), this->m_outlineSize * 0.5f);
	}
}

//void Cooldown::setSubWidgets(D2D1::Matrix3x2F matrix, MATRIX_TYPE type)
//{
//	switch (type)
//	{
//	case UIComponent::MATRIX_TYPE::ROTATION:
//		this->m_icon.setRotation(matrix);
//		break;
//	case UIComponent::MATRIX_TYPE::SCALE:
//		this->m_icon.setScale(matrix);
//		break;
//	case UIComponent::MATRIX_TYPE::TRANSLATION:
//		// We kinda need a special case for translation where we add the previous values togehter with the new ones
//		this->m_icon.setTranslation(matrix);
//		break;
//	case UIComponent::MATRIX_TYPE::SKEW:
//		this->m_icon.setSkew(matrix);
//		break;
//	default:
//		break;
//	}
//}

Cooldown::Cooldown(GridPosition position, std::wstring svgFile) noexcept
{
	this->m_gridPosition = position;
	this->m_position = this->m_gridPosition.getPosition();
	this->m_cooldown = this->m_position;

	this->m_icon = SVGLoader(position, svgFile);
	this->m_outlineSize = 4.0f;
	this->m_chargeDistance = this->m_outlineSize * 3.0f;
	this->m_chargesLeft = 0;

	this->m_backgroundColor = Color(0x2e222f, 0.75f);
	this->m_cooldownColor = Color(0x8d8e9e, 0.75f);
	this->m_chargeColor = Color(0xffffff, 1.0f);
	this->m_outlineColor = Color(0xffffff, 1.0f);

	this->m_cooldownSize = this->m_gridPosition.getAbsolutePosition().m_height * 0.f;
	this->m_cooldown = D2D1::RectF(
		this->m_position.left,
		this->m_position.bottom - this->m_cooldownSize,
		this->m_position.right,
		this->m_position.bottom
	);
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
	float size = (this->m_gridPosition.getAbsolutePosition().m_width - this->m_chargeDistance * 2.0f) / 3.0f;
	float column = 0.0f;
	float row = 0.0f;

	for (size_t i = 0; i < amount; i++)
	{
		if (i % 3 == 0)
		{
			column++;
			row = 0.0f;
		}

		float right = this->m_gridPosition.getAbsolutePosition().m_left + size - column * (size + m_chargeDistance);
		float left = right - size;
		float top = this->m_gridPosition.getAbsolutePosition().m_top + this->m_outlineSize * 0.5f + row * (size + m_chargeDistance);
		float bottom = top + size;
		row++;

		m_charges.push_back(D2D1::RectF(left, top, right, bottom));
	}
}

//void Cooldown::render()
//{
//	if (this->m_transform)
//	{
//		// Set transformation for the widget before drawing
//		Graphics2D::SetTransform(this->getTranslationMatrix() * this->getSkewMatrix() * this->getRotationMatrix() * this->getScaleMatrix());
//		
//		this->draw();
//
//		// Render icon using thier own matrix
//		this->m_icon.render();
//
//		// Set matrix again for the second renderpass
//		Graphics2D::SetTransform(this->getTranslationMatrix() * this->getSkewMatrix() * this->getRotationMatrix() * this->getScaleMatrix());
//		
//		this->drawFeedback();
//
//		// Reset the transformation so it does not affect the other widgets
//		Graphics2D::SetTransform(D2D1::Matrix3x2F::Identity());
//	}
//	else
//	{
//		this->draw();
//		this->m_icon.render();
//		this->drawFeedback();
//	}
//}

void Cooldown::updateChargeFeedback(int amount)
{
	this->m_chargesLeft = amount;
}

void Cooldown::updateCooldown(float percentage)
{
	//this->m_cooldownSize = this->m_gridPosition.getAbsolutePosition().m_height * percentage;
	//this->m_cooldown = D2D1::RectF(
	//	this->m_position.left,
	//	this->m_position.bottom - this->m_cooldownSize,
	//	this->m_position.right,
	//	this->m_position.bottom
	//);
}

void Cooldown::setWidgetColor(UINT32 color)
{
	m_cooldownColor.m_color = color;
	m_outlineColor.m_color = color;
}

void Cooldown::setCooldownColor(UINT32 color)
{
	m_cooldownColor.m_color = color;
}

void Cooldown::setOutlineColor(UINT32 color)
{
	m_outlineColor.m_color = color;
}

void Cooldown::setIcon(std::wstring fileName)
{
	this->m_icon = SVGLoader(this->m_gridPosition, fileName);
}
