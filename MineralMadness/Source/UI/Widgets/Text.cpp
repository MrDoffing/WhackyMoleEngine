#include "pch.h"
#include "Text.h"

Text::Text(D2D1_RECT_F textPosition, std::shared_ptr<IDWriteTextFormat> textFormat, std::wstring text) noexcept
{
	this->m_textFormat = textFormat;
	this->m_textBox = textPosition;
	this->m_text = text;
	this->m_textColor = 0xffffff;
	this->m_textOpacity = 1.0f;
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
		this->m_text.c_str(),
		(UINT32)m_text.length(),
		this->m_textFormat.get(),
		this->m_textBox,
		this->m_brush.Get()
	);
	this->endFrame();
}

// Function used to fetch the font we want to use, will be improved further once we can render
bool TextFormat::fetchFont(std::wstring fontFile)
{
	return !(AddFontResource(this->GetFontFilePath(fontFile).c_str()) == 0);
}

// Function used to remove fonts we have used, will be improved further once we can render
void TextFormat::removeFont(std::wstring fontFile)
{
	RemoveFontResource(this->GetFontFilePath(fontFile).c_str());
}

// Helper function for getting the filepath to the stored fonts
std::wstring TextFormat::GetFontFilePath(std::wstring fontFile)
{
	std::wstring FilePath;

	//Get current directory
	TCHAR NPath[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, NPath);
	FilePath.append(NPath);

	//Get font file
	FilePath.append(L"\\UI\\Fonts\\");
	FilePath.append(fontFile);

	return FilePath;
}

// The constructor both fetches the fonts and saves the format,
// For now it also holds the text factory as it will be the only one using it.
// But this will be moved away later.
TextFormat::TextFormat(std::wstring fontName, std::wstring fontFile, float size) noexcept
{
	// Creating the text factory
	//DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), m_textFactory);

	// Fetching fonts and creating format
	if(fetchFont(fontFile)) {
	m_textFactory->GetSystemFontCollection(&m_fontCollection, false);
	this->m_textFactory->CreateTextFormat(
		fontName.c_str(),
		m_fontCollection.Get(),
		DWRITE_FONT_WEIGHT_REGULAR,
		DWRITE_FONT_STYLE_NORMAL,
		DWRITE_FONT_STRETCH_NORMAL,
		size,
		L"en-us",
		&m_textFormat
	);

	m_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	}
}

// To be able to reuse the format
IDWriteTextFormat* TextFormat::GetTextFormat()
{
	return this->m_textFormat.Get();
}

void TextFormat::ChangeTextAlignment(DWRITE_TEXT_ALIGNMENT alignment)
{
	m_textFormat->SetTextAlignment(alignment);
}
