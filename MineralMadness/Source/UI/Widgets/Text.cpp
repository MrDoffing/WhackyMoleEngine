#include "Text.h"

Text::Text() noexcept
{
	m_textFactory->GetSystemFontCollection(&m_textFont, false);

	m_textFactory->CreateTextFormat(
		L"Tenika",
		m_textFont.Get(),
		DWRITE_FONT_WEIGHT_REGULAR,
		DWRITE_FONT_STYLE_NORMAL,
		DWRITE_FONT_STRETCH_NORMAL,
		30.0f,
		L"en-us",
		&m_textFormat
	);

	m_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
}

void Text::setText(std::wstring text)
{
	this->m_text = text;
}

D2D1_RECT_F Text::getTextBox() const
{
	return m_textBox;
}

void Text::update()
{
	m_textBox = D2D1::RectF(
		left,
		top,
		right,
		bottom
	);
}

void Text::render()
{
	this->beginFrame();
	this->updateBrush(m_textColor, m_textOpacity);
	m_renderTarget.Get()->DrawTextW(
		m_text.c_str(),
		(UINT32)m_text.length(),
		m_textFormat.Get(),
		m_textBox,
		m_brush.Get()
	);
	this->endFrame();
}
