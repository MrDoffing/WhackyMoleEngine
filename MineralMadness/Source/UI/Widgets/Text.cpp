#include "pch.h"
#include "Text.h"

Text::Text() noexcept
{
	m_text = L"Text Holder";
	m_color = 0xffffff;
	m_opacity = 1.0f;
}

Text::Text(D2D1_RECT_F textPosition, IDWriteTextFormat* textFormat, std::wstring text) noexcept
{
	m_format = textFormat;
	m_position = textPosition;
	m_text = text;
	m_color = 0xffffff;
	m_opacity = 1.0f;
}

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
	Graphics::getInstance()->get2DRenderTarget()->DrawTextW(
		this->m_text.c_str(),
		(UINT32)m_text.length(),
		this->m_format.Get(),
		this->m_position,
		this->m_brush.Get()
	);
	this->endFrame();
}

//-------------------------------------------------------------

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
		m_fontName.c_str(),
		m_fontCollection.Get(),
		m_fontWeight,
		m_fontStyle,
		m_fontStrech,
		m_size,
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

// Function used to fetch the font from the system which we want to use
bool TextFormat::fetchFont(std::wstring fontFile)
{
	return !(AddFontResource(this->GetFontFilePath(fontFile).c_str()) == 0);
}

// Function used to remove fonts we have used
void TextFormat::removeFont(std::wstring fontFile)
{
	RemoveFontResource(this->GetFontFilePath(fontFile).c_str());
}

// Helper function for getting the filepath to the stored font
std::wstring TextFormat::GetFontFilePath(std::wstring fontFile)
{
	std::wstring FilePath;

	//Get current directory
	TCHAR NPath[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, NPath);
	FilePath.append(NPath);

	//Get font file
	FilePath.append(L"\\Source\\UI\\Fonts\\");
	FilePath.append(fontFile);

	return FilePath;
}

TextFormat::TextFormat(std::wstring fontName, std::wstring fontFile, float size) noexcept
{
	m_textFactory = Graphics::getInstance()->getTextFactory();

	m_size = size;
	m_fontName = fontName;
	m_fontFile = fontFile;
	m_fontStyle = DWRITE_FONT_STYLE_NORMAL;
	m_fontWeight = DWRITE_FONT_WEIGHT_REGULAR;
	m_fontStrech = DWRITE_FONT_STRETCH_NORMAL;
	m_textAlignment = DWRITE_TEXT_ALIGNMENT_CENTER;

	// If a file is provided, download and fetch the file first before creating the format
	if (!m_fontFile.empty())
	{
		if (fetchFont(m_fontFile))
		{
			fetchSystemfonts();
			createFormat();
		}
	}
	else 
	{
		fetchSystemfonts();
		createFormat();
	}
}

TextFormat::~TextFormat()
{
	if (!m_fontFile.empty())
	{
		removeFont(m_fontFile);
	}
}

void TextFormat::changeTextAlignment(DWRITE_TEXT_ALIGNMENT alignment)
{
	m_textAlignment = alignment;
}

void TextFormat::changeFontStyle(DWRITE_FONT_STYLE style)
{
	m_fontStyle = style;
	createFormat();
}

void TextFormat::changeFontWeight(DWRITE_FONT_WEIGHT weight)
{
	m_fontWeight = weight;
	createFormat();
}

void TextFormat::changeFontStrech(DWRITE_FONT_STRETCH strech)
{
	m_fontStrech = strech;
	createFormat();
}

void TextFormat::changeFontSize(float size)
{
	m_size = size;
	createFormat();
}

// Every time one of the change functions are used the object has to be recreated.
// Therefore it is important to refetch the format.
IDWriteTextFormat* TextFormat::GetFormat()
{
	return this->m_textFormat.Get();
}
