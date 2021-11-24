#include "pch.h"
#include "Tutorial.h"

void Tutorial::scale()
{
	// Will scale later
}

void Tutorial::update()
{
	this->m_titleBackground = D2D1::RectF(
		this->m_gridPosition.getAbsolutePosition().m_left,
		this->m_gridPosition.getAbsolutePosition().m_top,
		this->m_gridPosition.getAbsolutePosition().m_right,
		this->m_gridPosition.getAbsolutePosition().m_top - this->m_titlebarHeight);

	this->m_background = D2D1::RectF(
		this->m_titleBackground.left,
		this->m_titleBackground.bottom,
		this->m_titleBackground.right,
		this->m_gridPosition.getAbsolutePosition().m_bottom);

	this->m_title.setAbsolutePosition(
		this->m_titleBackground.left,
		this->m_titleBackground.right,
		this->m_titleBackground.top,
		this->m_titleBackground.bottom);

	this->m_text.setAbsolutePosition(
		this->m_background.left,
		this->m_background.right,
		this->m_background.top,
		this->m_background.bottom);
}

void Tutorial::draw()
{
	this->setBrush(this->m_backgroundColor.m_color, this->m_backgroundColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_background, this->m_brush.Get());

	this->setBrush(this->m_titleBackgroundColor.m_color, this->m_titleBackgroundColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_titleBackground, this->m_brush.Get());

	this->m_title.draw();
	this->m_text.draw();
}

Tutorial::Tutorial(GridPosition position, std::wstring title, std::wstring text) noexcept
{
	this->m_gridPosition = position;
	this->m_titleBackground = D2D1::RectF(
		this->m_gridPosition.getAbsolutePosition().m_left,
		this->m_gridPosition.getAbsolutePosition().m_top,
		this->m_gridPosition.getAbsolutePosition().m_right,
		this->m_gridPosition.getAbsolutePosition().m_top + this->m_titlebarHeight);

	this->m_background = D2D1::RectF(
		this->m_titleBackground.left,
		this->m_titleBackground.bottom,
		this->m_titleBackground.right,
		this->m_gridPosition.getAbsolutePosition().m_bottom);
	
	this->m_title.setText(title);
	this->m_title.setAbsolutePosition(
		this->m_titleBackground.left,
		this->m_titleBackground.right,
		this->m_titleBackground.top,
		this->m_titleBackground.bottom);
	this->m_title.setColor(0xffffff, 1.0f);

	this->m_text.setText(text);
	this->m_text.setAbsolutePosition(
		this->m_background.left,
		this->m_background.right,
		this->m_background.top,
		this->m_background.bottom);
	this->m_text.setColor(0xffffff, 1.0f);

	this->m_backgroundColor = Color(0x2e222f, 0.75f);
	this->m_titleBackgroundColor = Color(0xfb6b1d, 1.0f);
}

void Tutorial::setTitleFormat(std::shared_ptr<TextFormat> textFormat)
{
	this->m_title.setFormat(textFormat);
}

void Tutorial::setTextFormat(std::shared_ptr<TextFormat> textFormat)
{
	this->m_text.setFormat(textFormat);
}

void Tutorial::setText(std::wstring text)
{
	this->m_text.setText(text);
}

void Tutorial::setTitle(std::wstring title)
{
	this->m_title.setText(title);
}

void Tutorial::setOpacity(float alpha)
{
	this->m_backgroundColor.m_opacity = alpha;
	this->m_titleBackgroundColor.m_opacity = alpha;
	this->m_title.setOpacity(alpha);
	this->m_text.setOpacity(alpha);
}
