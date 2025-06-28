#include "pch.h"
#include "FontLoader.h"
#include "UITextFormats.h"
#include "Text.h"
#include "SplitString.h"


// Measures a text in pixels based on the font and font size.
float2 measureText(const std::wstring& text, const std::wstring& fontName, float fontSize)
{
	float2 pixelSize;

	std::shared_ptr<TextFormat> textFormat = UITextFormats::CreateFormat(
		fontName,
		fontSize,
		DWRITE_TEXT_ALIGNMENT_JUSTIFIED,
		DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	Microsoft::WRL::ComPtr<IDWriteTextLayout> textLayout;
	HRESULT check = FontLoader::getInstance()->getTextFactory()->CreateTextLayout(
		text.c_str(),
		(UINT32)text.length(),
		textFormat->GetFormat(),
		FLT_MAX,
		FLT_MAX,
		&textLayout
	);

	DWRITE_TEXT_METRICS metrics;
	textLayout->GetMetrics(&metrics);

	pixelSize.x = metrics.width;
	pixelSize.y = metrics.height;

	return pixelSize;
}

// Clips the text to fit within a specified pixel width, removing characters from the end until it fits.
std::wstring clipTextWidth(const std::wstring& text, const std::wstring& fontName, float fontSize, float maxPixelWidth)
{
	std::wstring finalText;

	std::vector<std::wstring> lines = splitWString(text, L'\n');

	float2 lineSize;
	std::wstring currentLine;
	for (unsigned int i = 0; i < lines.size(); i++)
	{
		currentLine = lines[i];
		lineSize = measureText(currentLine, fontName, fontSize);

		while (lineSize.x > maxPixelWidth && currentLine.length() > 0)
		{
			currentLine.pop_back();
			lineSize = measureText(currentLine, fontName, fontSize);
		}

		lines[i] = currentLine;
	}

	for (unsigned int i = 0; i < lines.size(); i++)
	{
		finalText += lines[i];
		if (i < lines.size() - 1)
		{
			finalText += L"\n"; // Add line break if not the last line
		}
	}

	return finalText;
}

// Clips the text to fit within a specified pixel height, removing text lines from the end until it fits.
std::wstring clipTextHeight(const std::wstring& text, const std::wstring& fontName, float fontSize, float maxPixelHeight)
{
	std::wstring finalText;

	std::vector<std::wstring> lines = splitWString(text, L'\n');

	float textHeight = 0.0f;
	float currentLineHeight = 0.0f;
	for (unsigned int i = 0; i < lines.size(); i++)
	{
		currentLineHeight = measureText(lines[i], fontName, fontSize).y;

		if (textHeight + currentLineHeight <= maxPixelHeight)
		{
			finalText += lines[i];
			textHeight += currentLineHeight;
		}
		else
		{
			break;
		}

		if (i < lines.size() - 1)
		{
			finalText += L"\n"; // Add line break if not the last line
		}
	}

	return finalText;
}


// Truncates the text to fit within a specified pixel width, adding "..." at the end if it exceeds the width.
// The added "..." is still within the pixel width limit.
std::wstring truncateTextWidth(const std::wstring& text, const std::wstring& fontName, float fontSize, float maxPixelWidth)
{
	std::wstring finalText;

	std::vector<std::wstring> lines = splitWString(text, L'\n');

	float2 lineSize;
	std::wstring currentLine;
	for (unsigned int i = 0; i < lines.size(); i++)
	{
		bool characterWasRemoved = false;

		currentLine = lines[i];
		lineSize = measureText(currentLine + L"...", fontName, fontSize);

		while (lineSize.x > maxPixelWidth && currentLine.length() > 0)
		{
			characterWasRemoved = true;
			currentLine.pop_back();
			lineSize = measureText(currentLine + L"...", fontName, fontSize);
		}

		if (characterWasRemoved)
		{
			currentLine += L"...";
		}

		lines[i] = currentLine;
	}

	for (unsigned int i = 0; i < lines.size(); i++)
	{
		finalText += lines[i];
		if (i < lines.size() - 1)
		{
			finalText += L"\n"; // Add line break if not the last line
		}
	}

	return finalText;
}



Text::Text(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text) noexcept
{
	this->m_textFormat = textFormat;
	this->m_format = this->m_textFormat->GetFormat();
	this->m_gridPosition = position;
	this->m_position = this->m_gridPosition.getPosition();
	this->m_text = text;
	this->m_renderTextBox = false;

	m_textBrush.setSolidColor(Color(0xffffff, 1.f));
}

DynamicBrush& Text::getFillBrush()
{
	return m_textBrush;
}

void Text::setText(std::wstring text)
{
	this->m_text = text;
}

void Text::setText(std::string text)
{
	std::wstring wText = std::wstring(text.begin(), text.end());
	setText(wText);
}

void Text::setColor(UINT32 hexColor, float opacity)
{
	m_textBrush.setSolidColor(Color(hexColor, opacity));
}

void Text::setColor(Color color)
{
	m_textBrush.setSolidColor(color);
}

void Text::setOpacity(float alpha)
{
	if (m_textBrush.getBrushType() == DynamicBrush::BrushType::Solid) {
		ID2D1SolidColorBrush* brush = static_cast<ID2D1SolidColorBrush*>(m_textBrush.getBrush());
		D2D1_COLOR_F color = brush->GetColor();
		color.a = alpha;
		brush->SetColor(color);
	}
}

void Text::setFormat(std::shared_ptr<TextFormat> textFormat)
{
	this->m_textFormat = textFormat;
	this->m_format = this->m_textFormat->GetFormat();
}

void Text::setFontSize(float size)
{
	this->m_textFormat->setFontSize(size);
}

void Text::setLineBreakFormat(LineBreakFormat format)
{
	m_lineBreakFormat = format;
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
	adjustLineBreakFormat();

	Graphics2D::DrawTextW(
		this->m_displayText.c_str(),
		(UINT32)m_displayText.length(),
		this->m_format.Get(),
		this->m_position,
		this->m_textBrush.getBrush()
	);

	if (this->m_renderTextBox)
	{
		Graphics2D::DrawRectangle(this->m_position, this->m_textBrush.getBrush());
	}
}

// Helper function for when you want to know where a text actually is positioned
void Text::renderTextBox()
{
	this->m_renderTextBox = true;
}

void Text::adjustLineBreakFormat()
{
	switch (m_lineBreakFormat)
	{
	default:	// Wrapping is the default case
	case Wrapping:
		m_displayText = m_text;
		break;
	case Clipping:
		m_displayText = clipTextHeight(m_text, m_textFormat->getFontName(), m_textFormat->getFontSize(), m_gridPosition.getAbsolutePosition().m_height);
		m_displayText = clipTextWidth(m_displayText, m_textFormat->getFontName(), m_textFormat->getFontSize(), m_gridPosition.getAbsolutePosition().m_width);
		break;
	case Truncating:
		m_displayText = clipTextHeight(m_text, m_textFormat->getFontName(), m_textFormat->getFontSize(), m_gridPosition.getAbsolutePosition().m_height);
		m_displayText = truncateTextWidth(m_displayText, m_textFormat->getFontName(), m_textFormat->getFontSize(), m_gridPosition.getAbsolutePosition().m_width);
		break;
	}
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
