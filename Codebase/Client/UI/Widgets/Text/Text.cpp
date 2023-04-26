#include "pch.h"
#include "FontLoader.h"
#include "Text.h"

Text::Text(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text) noexcept
{
	this->m_textFormat = textFormat;
	this->m_format = this->m_textFormat->GetFormat();
	this->m_gridPosition = position;
	this->m_position = this->m_gridPosition.getPosition();
	this->m_text = text;
	this->m_color.m_color = 0xffffff;
	this->m_color.m_opacity = 1.0f;
	this->m_renderTextBox = false;
}

void Text::setText(std::wstring text)
{
	this->m_text = text;
}

void Text::setColor(UINT32 hexColor, float opacity)
{
	this->m_color.m_color = hexColor;
	this->m_color.m_opacity = opacity;
}

void Text::setColor(Color color)
{
	this->m_color = color;
}

void Text::setOpacity(float alpha)
{
	this->m_color.m_opacity = alpha;
}

void Text::setFormat(std::shared_ptr<TextFormat> textFormat)
{
	this->m_textFormat = textFormat;
	this->m_format = this->m_textFormat->GetFormat();
}

IDWriteTextLayout* Text::getTextLayout()
{
	if (this->createTextLayout()) 
	{
		return this->m_layout.Get();
	}
	else
	{
		return nullptr;
	}
}

std::wstring Text::getText() const
{
	return m_text;
}

D2D1_RECT_F Text::getPosition() const
{
	return m_position;
}

void Text::scale()
{
	this->m_textFormat->scaleFont(this->m_currentScale);
	this->m_format = this->m_textFormat->GetFormat();
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->update();
}

// For now we currently do not have scalable UI,
// This will be fixed at a later stage and will happen in this function.
void Text::update()
{
	this->m_position = this->m_gridPosition.getPosition();
}

// The render works by first setting the color and opacity.
// Then the text object needs to know the position, format and length before it can render.
void Text::draw(const D2D1::Matrix3x2F& transform)
{
	this->setBrush(m_color.m_color, m_color.m_opacity);
	Graphics2D::DrawTextW(
		this->m_text.c_str(),
		(UINT32)m_text.length(),
		this->m_format.Get(),
		this->m_position,
		this->m_brush.Get()
	);

	if (this->m_renderTextBox) 
	{
		Graphics2D::DrawRectangle(this->m_position, this->m_brush.Get());
	}
}

// Helper function for when you want to know where a text actually is positioned
void Text::renderTextBox()
{
	this->m_renderTextBox = true;
}

bool Text::createTextLayout()
{
	HRESULT check = FontLoader::getInstance()->getTextFactory()->CreateTextLayout(
		this->m_text.c_str(),
		(UINT32)m_text.length(),
		this->m_format.Get(),
		this->m_gridPosition.getAbsolutePosition().m_width,
		this->m_gridPosition.getAbsolutePosition().m_height,
		&m_layout
	);

	if (FAILED(check))
	{
		ErrorLogger::logError("(TextFormat::createTextLayout) Failed creating the text layout!", check);
		return false;
	}
	else
	{
		return true;
	}
}
