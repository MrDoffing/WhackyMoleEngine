#include "pch.h"
#include "Text.h"

Text::Text() noexcept
{
	m_text = L"Look at this fine cheese";
	m_color = 0xffffff;
	m_opacity = 1.0f;
	this->createBrush(m_color, m_opacity);
}

//Text::Text(D2D1_RECT_F textPosition, TextFormat* textFormat, std::wstring text) noexcept
//{
//	m_format = textFormat->GetFormat();
//	m_position = textPosition;
//	m_text = text;
//	m_color = 0xffffff;
//	m_opacity = 1.0f;
//}

// For changing the text,
// useful in case you wanted to change the text after interacting with something.
void Text::changeText(std::wstring text)
{
	this->m_text = text;
}

void Text::changePosition(D2D1_RECT_F position)
{
	m_position = position;
}

void Text::changeColor(UINT32 hexColor, float opacity)
{
	m_color = hexColor;
	m_opacity = opacity;
}

void Text::changeFormat(IDWriteTextFormat* format)
{
	m_format = format;
}

// Sometimes it is good to be able to get the textBox,
// in case you want to create objects relative to it.
D2D1_RECT_F Text::getPosition() const
{
	return m_position;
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
	this->updateBrush(m_color, m_opacity);
	m_renderTarget.Get()->DrawTextW(
		this->m_text.c_str(),
		(UINT32)m_text.length(),
		this->m_format.Get(),
		this->m_position,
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

void TextFormat::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (DelegateTextFactoryEvent::getEventID() == id)
	{
		const DelegateTextFactoryEvent* v = static_cast<const DelegateTextFactoryEvent*>(e);
		this->m_textFactory = v->m_textFactory;
	}
}

// The constructor both fetches the fonts and saves the format,
// For now it also holds the text factory as it will be the only one using it.
// But this will be moved away later.
TextFormat::TextFormat(std::wstring fontName, std::wstring fontFile, float size) noexcept
{
	m_textFactory = Graphics::getInstance()->getTextFactory();
	m_textFactory->GetSystemFontCollection(&m_fontCollection, false);

	// Fetching fonts and creating format
	if(fetchFont(fontFile)) 
	{

	}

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

// To be able to reuse the format
IDWriteTextFormat* TextFormat::GetFormat()
{
	return this->m_textFormat.Get();
}

void TextFormat::ChangeTextAlignment(DWRITE_TEXT_ALIGNMENT alignment)
{
	m_textFormat->SetTextAlignment(alignment);
}
