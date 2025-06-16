#include "pch.h"
#include "FontLoader.h"
#include "Text.h"



float2 MeasureText(const std::wstring& text, std::shared_ptr<TextFormat>& format)
{
	float2 size;
	
	Microsoft::WRL::ComPtr<IDWriteTextFormat> textFormat = format->GetFormat();

	Microsoft::WRL::ComPtr<IDWriteTextLayout> textLayout;
	HRESULT check = FontLoader::getInstance()->getTextFactory()->CreateTextLayout(
		text.c_str(),
		(UINT32)text.length(),
		textFormat.Get(),
		FLT_MAX,
		FLT_MAX,
		&textLayout
	);

	DWRITE_TEXT_METRICS metrics;
	textLayout->GetMetrics(&metrics);

	size.x = metrics.width;
	size.y = metrics.height;

	return size;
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

// This function is used to clip the text to a maximum pixel width.
// Characters at the end of the text will be removed untile the text is at specified pixel width.
// The removed text will be returned as a wstring.
std::wstring Text::clipText(float maxPixelWidth)
{
	std::wstring clippedText;

	if (getPixelSize().x > maxPixelWidth)
	{
		std::wstring tempText = getText();
		while (getPixelSize().x > maxPixelWidth && tempText.length() > 0)
		{
			clippedText = tempText.back() + clippedText;
			tempText.pop_back();
			setText(tempText);
		}
	}

	return clippedText;
}

// This function is used to clip the text to a maximum pixel width and appends '...' at the end.
// Characters at the end of the text will be removed untile the text is at specified pixel width.
// The removed text will be returned as a wstring.
std::wstring Text::shortenText(float maxPixelWidth)
{
	std::wstring clippedText;

	if (getPixelSize().x > maxPixelWidth)
	{
		std::wstring tempText = getText();
		while (getPixelSize().x > maxPixelWidth && tempText.length() > 0)
		{
			clippedText = tempText.back() + clippedText;
			tempText.pop_back();
			setText(tempText + L"...");
		}
	}

	return clippedText;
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

float2 Text::getPixelSize()
{
	float2 pixelSize = float2::Zero;
	IDWriteTextLayout* layout = getTextLayout();

	if (!layout)
	{
		ErrorLogger::logError("(Text::getPixelSize) Unable to get text layout!");
	}
	else
	{
		DWRITE_TEXT_METRICS textMatrix;
		layout->GetMetrics(&textMatrix);

		pixelSize.x = textMatrix.width;
		pixelSize.y = textMatrix.height;
	}

	return pixelSize;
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
	Graphics2D::DrawTextW(
		this->m_text.c_str(),
		(UINT32)m_text.length(),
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
