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
		this->m_gridPosition.getAbsolutePosition().m_width,
		this->m_gridPosition.getAbsolutePosition().m_height,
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
		uint32 glyphCount = m_text.length();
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

bool CustomText::createTransformedGeometry()
{
	// Transform the geometry based on the baseline
	D2D1::Matrix3x2F const translation = D2D1::Matrix3x2F(
		1.0f, 0.0f,
		0.0f, 1.0f,
		0.0f, 500.0f
	);

	HRESULT check = Graphics2DFactory::CreateTransformedGeometry(m_pathGeometry.Get(), &translation, &m_transformedGeometry);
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

void CustomText::draw(const D2D1::Matrix3x2F& transform)
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	HRESULT check = Graphics2DFactory::CreateTransformedGeometry(m_pathGeometry.Get(), &transform, &m_transformedGeometry);
	if (FAILED(check)) {
		ErrorLogger::logError("(CustomText::createTransformedGeometry) Failed creating a transformed geometry!\n", check);
	}

	if(m_pathGeometry != nullptr){
		// Outline
		if (m_outlineWidth > 0.f && !m_outlineBrush.isNull()){
			Graphics2D::DrawGeometry(m_transformedGeometry.Get(), m_outlineBrush.getBrush(), m_outlineWidth);
		}

		// Fill shape
		if (!m_textBrush.isNull()){
			Graphics2D::FillGeometry(m_transformedGeometry.Get(), m_textBrush.getBrush());
		}
	}
}

void CustomText::setDefeatStyle()
{
}

void CustomText::setVictoryStyle()
{
}

CustomText::CustomText(GridPosition position, std::shared_ptr<TextFormat> textFormat, std::wstring text, textStyle style) noexcept
{
	UIComponent::setGridPosition(position);
	m_outlineWidth = 50.0f;
	m_textFormat = textFormat;
	m_text = text;

	m_textBrush.setSolidColor(Color(0xffffff, 0.75f));
	m_outlineBrush.setSolidColor(Color(0x8FD3FF, 1.0f));

	this->init();
}

void CustomText::setOutlineColor(Color color)
{
	m_outlineBrush.setSolidColor(color);
}

void CustomText::setTextFillColor(Color color)
{
	m_textBrush.setSolidColor(color);
}

void CustomText::setOutlineWidth(float size)
{
	m_outlineWidth = size;
}

void CustomText::setPremadeStyle(textStyle style)
{
}

void CustomText::setTextRenderStyle(textRenderStyle style)
{
	m_style = style;
}

void CustomText::init()
{
	createTextLayout();
	createPathGeometry();
	createGeometrySink();
	createTransformedGeometry();
}


// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -



// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -