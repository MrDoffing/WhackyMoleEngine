#include "pch.h"
#include "Text.h"

Text::Text() noexcept
{
	this->m_textBox = D2D1::RectF(50.0f, 100.0f, 10.0f, 150.0f);
	this->m_text = L"Text holder";
	this->m_textColor = 0xffffff;
	this->m_textOpacity = 1.0f;

	m_textFactory->GetSystemFontCollection(&m_textFont, false);									// For fetching the font from the system
	this->m_textFactory->CreateTextFormat(														// For creating the format the text object will use
		L"Comic Sans",
		m_textFont.Get(),
		DWRITE_FONT_WEIGHT_REGULAR,
		DWRITE_FONT_STYLE_NORMAL,
		DWRITE_FONT_STRETCH_NORMAL,
		18.0f,
		L"en-us",
		&m_textFormat
	);

	m_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
}

Text::Text(D2D1_RECT_F textPosition, std::wstring text, std::wstring font, float size, DWRITE_TEXT_ALIGNMENT alignment) noexcept
{
	this->m_textBox = textPosition;
	this->m_text = text;
	this->m_textColor = 0xffffff;
	this->m_textOpacity = 1.0f;

	m_textFactory->GetSystemFontCollection(&m_textFont, false);									// For fetching the font from the system
	this->m_textFactory->CreateTextFormat(														// For creating the format the text object will use
		font.c_str(),
		m_textFont.Get(),
		DWRITE_FONT_WEIGHT_REGULAR,
		DWRITE_FONT_STYLE_NORMAL,
		DWRITE_FONT_STRETCH_NORMAL,
		size,
		L"en-us",
		&m_textFormat
	);

	m_textFormat->SetTextAlignment(alignment);
}

// For changing the text,
// useful in case you wanted to change the text after interacting with something.
void Text::changeText(std::wstring text)
{
	this->m_text = text;
}

void Text::changeTextBox(D2D1_RECT_F position)
{
	this->m_textBox = position;
}

void Text::changeTextColor(UINT32 hexColor, float opacity)
{
	this->m_textColor = hexColor;
	this->m_textOpacity = opacity;
}

// Sometimes it is good to be able to get the textBox,
// in case you want to create objects relative to it.
D2D1_RECT_F Text::getTextBox() const
{
	return m_textBox;
}

// For now we currently do not have scalable UI,
// This will be fixed at a later stage and will happen in this function.
void Text::update()
{
	m_textBox = D2D1::RectF(
		this->m_textBox.left,
		this->m_textBox.top,
		this->m_textBox.right,
		this->m_textBox.bottom
	);
}

// To render works by first setting the color and opacity,
// Then the text object needs to know the position, format and length before it can render.
// Important to note is that everything is bound to the renderTarget using pointers.
// This will later allow reusing of pointers!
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
