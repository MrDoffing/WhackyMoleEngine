#include "pch.h"
#include "Text.h"

// This function fetches a collection of all fonts that are installed on the system.
void TextFormat::fetchSystemfonts()
{
	HRESULT check = m_textFactory->GetSystemFontCollection(&m_fontCollection, false);
	if (FAILED(check))
	{
		ErrorLogger::logError("(TextFormat::TextFormat) Failed using the textFactory to fetch the system font collection!\n", check);
	}

}

void TextFormat::createFormat()
{
	HRESULT check = this->m_textFactory->CreateTextFormat(
		this->m_fontName.c_str(),
		this->m_fontCollection.Get(),
		this->m_fontWeight,
		this->m_fontStyle,
		this->m_fontStrech,
		this->m_currentSize,
		L"en-us",
		&m_textFormat
	);
	if (FAILED(check))
	{
		ErrorLogger::logError("(TextFormat::TextFormat) Failed creating the text format!\n", check);
	}
	else
	{
		m_textFormat->SetTextAlignment(m_textAlignment);
	}
}

TextFormat::TextFormat(std::wstring fontName, float size) noexcept
{
	this->m_textFactory = Graphics::getInstance()->getTextFactory();

	this->m_size = size;
	this->m_currentSize = this->m_size;
	this->m_fontName = fontName;
	this->m_fontStyle = DWRITE_FONT_STYLE_NORMAL;
	this->m_fontWeight = DWRITE_FONT_WEIGHT_REGULAR;
	this->m_fontStrech = DWRITE_FONT_STRETCH_NORMAL;
	this->m_textAlignment = DWRITE_TEXT_ALIGNMENT_CENTER;

	fetchSystemfonts();
	createFormat();
}

void TextFormat::changeTextAlignment(DWRITE_TEXT_ALIGNMENT alignment)
{
	this->m_textAlignment = alignment;
	m_textFormat->SetTextAlignment(this->m_textAlignment);
}

void TextFormat::changeFontStyle(DWRITE_FONT_STYLE style)
{
	this->m_fontStyle = style;
	createFormat();
}

void TextFormat::changeFontWeight(DWRITE_FONT_WEIGHT weight)
{
	this->m_fontWeight = weight;
	createFormat();
}

void TextFormat::changeFontStrech(DWRITE_FONT_STRETCH strech)
{
	this->m_fontStrech = strech;
	createFormat();
}

void TextFormat::changeFontSize(float size)
{
	m_size = size;
	this->m_currentSize = m_size;
	createFormat();
}

void TextFormat::scaleFont(float percentage)
{
	this->m_currentSize = m_size * percentage;
	createFormat();
}

// Every time one of the change functions are used the object has to be recreated.
// Therefore it is important to refetch the format.
IDWriteTextFormat* TextFormat::GetFormat()
{
	return this->m_textFormat.Get();
}

//--------------------------------------------------------------------------------------------------------

Text::Text(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text) noexcept
{
	this->m_textFormat = textFormat;
	this->m_format = this->m_textFormat->GetFormat();
	this->m_gridPosition = position;
	this->m_position = this->m_gridPosition.getPosition();
	this->m_text = text;
	this->m_color.m_color = 0xffffff;
	this->m_color.m_opacity = 1.0f;
}

void Text::changeText(std::wstring text)
{
	this->m_text = text;
}

void Text::changeGridPosition(GridPosition position)
{
	this->m_gridPosition = position;
	this->m_position = this->m_gridPosition.getPosition();
}

void Text::changePosition(float left, float right, float top, float bottom)
{
	this->m_gridPosition.changeCurrentPosition(left, right, top, bottom);
	this->m_position = this->m_gridPosition.getPosition();
}

void Text::changeColor(UINT32 hexColor, float opacity)
{
	this->m_color.m_color = hexColor;
	this->m_color.m_opacity = opacity;
}

void Text::changeFormat(std::shared_ptr<TextFormat> textFormat)
{
	this->m_textFormat = textFormat;
	this->m_format = this->m_textFormat->GetFormat();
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
void Text::render()
{
	this->updateBrush(m_color.m_color, m_color.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->DrawTextW(
		this->m_text.c_str(),
		(UINT32)m_text.length(),
		this->m_format.Get(),
		this->m_position,
		this->m_brush.Get()
	);
}

// Helper function for when you want to know where a text actually is positioned
void Text::renderTextBox()
{
	Graphics::getInstance()->get2DdeviceContext()->DrawRectangle(this->m_position, this->m_brush.Get());
}
