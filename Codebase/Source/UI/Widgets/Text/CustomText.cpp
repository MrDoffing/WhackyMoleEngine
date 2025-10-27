#include "pch.h"
#include "CustomText.h"
#include "FontLoader.h"
#include "text2D.h"


bool CustomText::createTextLayout()
{
	HRESULT check = Text2D::CreateTextLayout(
		this->m_text.c_str(),
		(UINT32)m_text.length(),
		this->m_textFormat->GetFormat(),
		this->m_UIPosition.getWidth(),
		this->m_UIPosition.getHeight(),
		&m_layout
	);

	if (FAILED(check))	{
		ErrorLogger::logError("(CustomText::createTextLayout) Failed creating the text layout!", check);
	}
	return false;
}

bool CustomText::createPathGeometry()
{
	HRESULT check = Graphics2DFactory::CreatePathGeometry(&m_pathGeometry);
	if (FAILED(check)){
		ErrorLogger::logError("(CustomText::createPathGeometry) Failed using the 2Dfactory to create a pathGeometry!\n", check);
	}

    return SUCCEEDED(check);
}

bool CustomText::createGeometrySink()
{
    HRESULT check = m_pathGeometry->Open(&m_geometrySink);
    if (FAILED(check)) {
        ErrorLogger::logError("(CustomText::createGeometrySink) Failed opening the geometry sink!\n", check);
    }
    else
    {
		DWRITE_GLYPH_RUN m_glyphRun;
		uint32 glyphCount = (uint32)m_text.length();
		std::vector<uint32> str32(glyphCount);
		for (uint32 i = 0; i < glyphCount; i++) {
			str32[i] = m_text[i];
		}

		m_glyphRun.fontFace = FontLoader::getInstance()->getFontFace(m_textFormat->getFontName());

		std::vector<uint16> m_glyphIndices = std::vector<uint16>(glyphCount);
		m_glyphRun.fontFace->GetGlyphIndices(str32.data(), glyphCount, m_glyphIndices.data());
		std::vector<DWRITE_GLYPH_OFFSET> m_glyphOffsets = std::vector<DWRITE_GLYPH_OFFSET>(glyphCount);
		float EMSize = ConvertPointSizeToDIP(m_textFormat->getFontSize());

		m_glyphRun.fontEmSize = EMSize;
		m_glyphRun.glyphIndices = m_glyphIndices.data();
		m_glyphRun.glyphAdvances = nullptr;
		m_glyphRun.glyphOffsets = m_glyphOffsets.data();
		m_glyphRun.glyphCount = glyphCount;
		m_glyphRun.isSideways = false;
		m_glyphRun.bidiLevel = 0;


		check = FontLoader::getInstance()->getFontFace(m_textFormat->getFontName())->GetGlyphRunOutline(
			m_glyphRun.fontEmSize,
			m_glyphRun.glyphIndices,
			m_glyphRun.glyphAdvances,
			m_glyphRun.glyphOffsets,
			m_glyphRun.glyphCount,
			m_glyphRun.isSideways,
			m_glyphRun.bidiLevel % 2,
			m_geometrySink.Get()
		);

		if (FAILED(check)) {
			ErrorLogger::logError("(CustomText::createGeometrySink) Failed creating the geometry sink based on the text font!\n", check);
		}
		else
		{
			check = m_geometrySink.Get()->Close();
			if (FAILED(check)) {
				ErrorLogger::logError("(CustomText::createGeometrySink) Failed closing the geometry sink!\n", check);
			}
		}
    }
    return SUCCEEDED(check);
}

bool CustomText::createTransformedGeometry(float2 pos, ID2D1TransformedGeometry** transformedGeometry)
{
	// Transform the geometry based on the baseline
	D2D1::Matrix3x2F const translation = D2D1::Matrix3x2F(
		1.0f, 0.0f,
		0.0f, 1.0f,
		pos.x, pos.y
	);

	HRESULT check = Graphics2DFactory::CreateTransformedGeometry(m_pathGeometry.Get(), &translation, transformedGeometry);
	if (FAILED(check)) {
		ErrorLogger::logError("(CustomText::createTransformedGeometry) Failed creating a transformed geometry!\n", check);
	}

	return SUCCEEDED(check);
}

float CustomText::ConvertPointSizeToDIP(float points)
{
	return (points / 72.0f) * 96.0f;
}

DynamicBrush& CustomText::getFillBrush()
{
	return m_textBrush;
}

DynamicBrush& CustomText::getOutlineBrush()
{
	return m_outlineBrush;
}

DynamicBrush& CustomText::getBackgroundBrush()
{
	return m_backgroundBrush;
}

DynamicBrush& CustomText::getShadowBrush()
{
	return m_shadowBrush;
}

void CustomText::draw(const D2D1::Matrix3x2F& transform)
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	float2 begin = float2(-getTranslation().x, 0.0f);
	float2 end = float2(screenSize.x -getTranslation().x, 0.0f);

	float offset = 20.0f;
	m_backgroundBrush.setLinearGradientPoints(begin, end);
	m_background = D2D1::RectF(
		-getTranslation().x,
		(-m_hight * 0.5f) - m_backgroundHight + offset,
		screenSize.x - getTranslation().x,
		(-m_hight * 0.5f) + m_backgroundHight + offset
	);

	Graphics2D::FillRectangle(m_background, m_backgroundBrush.getBrush());

	if (m_renderShadow) {
		if (m_outlineWidth > 0.f && !m_shadowBrush.isNull() && m_renderOutline) {
			Graphics2D::DrawGeometry(m_transformedShadowGeometry.Get(), m_shadowBrush.getBrush(), m_outlineWidth);
		}

		// Fill shape
		if (!m_shadowBrush.isNull()) {
			Graphics2D::FillGeometry(m_transformedShadowGeometry.Get(), m_shadowBrush.getBrush());
		}
	}

	if (m_renderUnderline) {
		Graphics2D::DrawLine(
			D2D1::Point2F(0.0f - (m_outlineWidth * 0.5f), m_outlineWidth + m_shadowHeight),
			D2D1::Point2F(m_width + (m_outlineWidth * 0.5f), m_outlineWidth + m_shadowHeight),
			m_outlineBrush.getBrush(),
			m_underlineWidth
		);
	}


	if(m_transformedGeometry != nullptr){
		// Outline
		if (m_outlineWidth > 0.f && !m_outlineBrush.isNull() && m_renderOutline){
			Graphics2D::DrawGeometry(m_transformedGeometry.Get(), m_outlineBrush.getBrush(), m_outlineWidth);
		}

		// Fill shape
		if (!m_textBrush.isNull()){
			Graphics2D::FillGeometry(m_transformedGeometry.Get(), m_textBrush.getBrush());
		}
	}

	if (m_renderStrikeThrough) {
		Graphics2D::DrawLine(
			D2D1::Point2F(0.0f - (m_outlineWidth * 0.5f), (-m_hight * 0.5f) + m_strikeThroughOffset),
			D2D1::Point2F(m_width + (m_outlineWidth * 0.5f), (-m_hight * 0.5f) + m_strikeThroughOffset),
			m_outlineBrush.getBrush(),
			m_strikeThroughWidth
		);
	}
}

float2 CustomText::getTextMesurement()
{
	D2D1_RECT_F bounds;
	m_transformedGeometry->GetBounds(getMatrix(), &bounds);
	m_width = bounds.right - bounds.left;
	m_hight = bounds.bottom - bounds.top;
	return float2(m_width, m_hight);
}

void CustomText::setDefeatStyle()
{
	m_textFormat->setFontSize(158.0f);
	m_renderOutline = true;
	m_renderShadow = true;
	m_outlineWidth = 40.0f;
	m_shadowHeight = 15.0f;

	m_outlineBrush.setSolidColor(Color(0xffffff, 1.0f));
	m_textBrush.createLinearGradient(
		float2(0.0f, -m_hight),
		float2(0.0f, 0.0f),
		{
			D2D1::GradientStop(0.0f, D2D1::ColorF(0xB44D74, 1.0f)),
			D2D1::GradientStop(0.5f, D2D1::ColorF(0xE83B3B, 1.0f)),
			D2D1::GradientStop(1.0f, D2D1::ColorF(0xAE2334, 1.0f)),
		}
	);

	m_backgroundBrush.createLinearGradient(
		float2(0.0f, 0.0f),
		float2(m_width, 0.0f),
		{
			D2D1::GradientStop(0.0f, D2D1::ColorF(0x323353, 0.0f)),
			D2D1::GradientStop(0.4f, D2D1::ColorF(0xE83B3B, 1.0f)),
			D2D1::GradientStop(0.6f, D2D1::ColorF(0xE83B3B, 1.0f)),
			D2D1::GradientStop(1.0f, D2D1::ColorF(0x323353, 0.0f)),
		}
		);
	m_shadowBrush.setSolidColor(Color(0x552429, 1.0f));
}

void CustomText::setVictoryStyle()
{
	m_textFormat->setFontSize(158.0f);
	m_renderOutline = true;
	m_renderShadow = true;
	m_outlineWidth = 40.0f;
	m_shadowHeight = 15.0f;

	m_outlineBrush.setSolidColor(Color(0xffffff, 1.0f));
	m_textBrush.createLinearGradient(
		float2(0.0f, -m_hight),
		float2(0.0f, 0.0f),
		{
			D2D1::GradientStop(0.0f, D2D1::ColorF(0xF9C22B, 1.0f)),
			D2D1::GradientStop(0.5f, D2D1::ColorF(0xF79617, 1.0f)),
			D2D1::GradientStop(1.0f, D2D1::ColorF(0xFB6B1D, 1.0f)),
		}
		);

	m_backgroundBrush.createLinearGradient(
		float2(0.0f, 0.0f),
		float2(m_width, 0.0f),
		{
			D2D1::GradientStop(0.0f, D2D1::ColorF(0xE83B3B, 0.0f)),
			D2D1::GradientStop(0.4f, D2D1::ColorF(0xF79617, 1.0f)),
			D2D1::GradientStop(0.6f, D2D1::ColorF(0xF79617, 1.0f)),
			D2D1::GradientStop(1.0f, D2D1::ColorF(0xE83B3B, 0.0f)),
		}
		);
	m_shadowBrush.setSolidColor(Color(0xAE5211, 1.0f));
}

void CustomText::refreshUI()
{

}

CustomText::CustomText(UIPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text, textStyle style) noexcept
{
	UIComponent::setUIPosition(position);
	m_origin = position.getPosition();
	m_outlineWidth = 0.0f;
	m_textFormat = textFormat;
	m_text = text;
	m_width = 0.0f;
	m_hight = 0.0f;
	m_shadowHeight = 0.0f;
	m_strikeThroughOffset = 0.0f;
	m_strikeThroughWidth = 10.0f;
	m_underlineWidth = 10.0f;

	m_renderOutline = false;
	m_renderStrikeThrough = false;
	m_renderUnderline = false;
	m_renderShadow = false;

	m_textBrush.setSolidColor(Color(0xffffff, 1.0f));
	m_outlineBrush.setSolidColor(Color(0x8FD3FF, 0.5f));
	m_textBrush.setSolidColor(Color(0xffffff, 1.0f));

	if (style == textStyle::Defeat) {
		setDefeatStyle();
	}
	else if (style == textStyle::Victory) {
		setVictoryStyle();
	}
}

void CustomText::setTextFormat(std::shared_ptr<TextFormat> textFormat)
{
	m_textFormat = textFormat;
}

void CustomText::setOutlineColor(Color color)
{
	m_outlineBrush.setSolidColor(color);
}

void CustomText::setTextFillColor(Color color)
{
	m_textBrush.setSolidColor(color);
}

void CustomText::setShadowHeight(float hight)
{
}

void CustomText::setOutlineWidth(float size)
{
	m_outlineWidth = size;
}

void CustomText::setOutline(Color color, float size)
{
	m_outlineBrush.setSolidColor(color);
	m_outlineWidth = size;
}

void CustomText::setUnderline(float width)
{
	m_underlineWidth = width;
}

void CustomText::setstrikeThrough(float width, float offset)
{
	m_strikeThroughWidth = width;
	m_strikeThroughOffset = offset;
}

void CustomText::setText(std::wstring text)
{
	m_text = text;
}

void CustomText::renderUnderline(bool render)
{
	m_renderUnderline = render;
}

void CustomText::renderStrikeThrough(bool render)
{
	m_renderStrikeThrough = render;
}

void CustomText::renderOutline(bool render)
{
	m_renderOutline = render;
}

void CustomText::renderShadow(bool render)
{
	m_renderShadow = render;
}

void CustomText::init()
{
	createTextLayout();
	createPathGeometry();
	createGeometrySink();

	createTransformedGeometry(m_origin, &m_transformedGeometry);
	float2 shadow = float2(m_origin.x, m_origin.y + m_shadowHeight);
	createTransformedGeometry(shadow, &m_transformedShadowGeometry);

	//we need to measure text whenever we change the font or fontsize.
	getTextMesurement();
	m_textBrush.setLinearGradientPoints(float2(0.0f, -m_hight), float2(0.0f, 0.0f));
	m_backgroundBrush.setLinearGradientPoints(float2(0.0f, 0.0f), float2(m_width, 0.0f));
}