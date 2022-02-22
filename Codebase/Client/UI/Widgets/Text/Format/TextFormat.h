#pragma once

// This is the text UI format. For the purpose of being able to reuse formats we seperated it into its own module.
// It will handle font loading, binding, and general text styling.
// To use it togehter with the text objects call the function GetFormat();
class TextFormat
{
private:
	Microsoft::WRL::ComPtr<IDWriteFactory> m_textFactory;
	Microsoft::WRL::ComPtr<IDWriteFontCollection> m_fontCollection;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_textFormat;

	float m_size;
	float m_currentSize;
	std::wstring m_fontName;
	DWRITE_FONT_STYLE m_fontStyle;
	DWRITE_FONT_WEIGHT m_fontWeight;
	DWRITE_FONT_STRETCH m_fontStrech;
	DWRITE_TEXT_ALIGNMENT m_textAlignment;

	void fetchSystemfonts();
	void createFormat();
public:
	TextFormat(std::wstring fontName = L"Blogger Sans", float size = 18.0f) noexcept;
	virtual ~TextFormat() = default;

	void setTextAlignment(DWRITE_TEXT_ALIGNMENT alignment);
	void setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT alignment);
	void setFontStyle(DWRITE_FONT_STYLE style);
	void setFontWeight(DWRITE_FONT_WEIGHT weight);
	void setFontStrech(DWRITE_FONT_STRETCH strech);
	void setFontSize(float size);

	void scaleFont(float percentage);
	IDWriteTextFormat* GetFormat();
};