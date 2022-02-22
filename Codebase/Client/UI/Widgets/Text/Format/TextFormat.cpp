#include "pch.h"
#include "TextFormat.h"
#include "graphics.h"
#include "ErrorLogger.h"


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

void TextFormat::setTextAlignment(DWRITE_TEXT_ALIGNMENT alignment)
{
	this->m_textAlignment = alignment;
	m_textFormat->SetTextAlignment(this->m_textAlignment);
}

void TextFormat::setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT alignment)
{
	m_textFormat->SetParagraphAlignment(alignment);
}

void TextFormat::setFontStyle(DWRITE_FONT_STYLE style)
{
	this->m_fontStyle = style;
	createFormat();
}

void TextFormat::setFontWeight(DWRITE_FONT_WEIGHT weight)
{
	this->m_fontWeight = weight;
	createFormat();
}

void TextFormat::setFontStrech(DWRITE_FONT_STRETCH strech)
{
	this->m_fontStrech = strech;
	createFormat();
}

void TextFormat::setFontSize(float size)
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