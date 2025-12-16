#include "pch.h"
#include "WindowPanel.h"
#include "UIFonts.h"
#include "Palette.h"

void WindowPanel::refreshUI()
{
	D2D1_RECT_F rect = m_UIPosition.getRect();
	D2D1_RECT_F headerRect = D2D1::RectF(rect.left, rect.top - m_headerHeight, rect.right, rect.top);
	m_header->setUIPosition(UIPosition(headerRect.left + 20, headerRect.top, headerRect.right, headerRect.bottom));
	m_headerBackground->setUIPosition(headerRect);
	m_bodybackground->setUIPosition(UIPosition(rect.left, rect.top - m_headerHeight, rect.right, rect.bottom));

	m_headerBackground->getFillBrush().setLinearGradientPoints(float2(headerRect.left, headerRect.top), float2(headerRect.left, headerRect.bottom));
}

void WindowPanel::draw(const D2D1::Matrix3x2F& transform)
{
	m_bodybackground->render(transform);
	m_headerBackground->render(transform);
	m_header->render(transform);
}

std::shared_ptr<UIRectangle> WindowPanel::getBodyRectangle() const
{
	return m_bodybackground;
}

std::shared_ptr<UIRectangle> WindowPanel::getHeaderRectangle() const
{
	return m_headerBackground;
}

std::shared_ptr<Text> WindowPanel::getHeaderText() const
{
	return m_header;
}

void WindowPanel::setHeaderGradient(Color colorBegin, Color colorEnd)
{
	m_headerBackground->setVerticalFillGradient(colorBegin, colorEnd);
}

bool WindowPanel::isOpen() const
{
	return m_open;
}

void WindowPanel::updateinteraction()
{
}

WindowPanel::WindowPanel(
	UIPosition position,
	std::wstring header,
	float headerHeight,
	bool closable) :
	m_headerHeight(headerHeight),
	m_closable(closable)
{
	std::shared_ptr<TextFormat> headerTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 25.f);
	headerTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	headerTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_header = std::make_shared<Text>(UIPosition(), headerTextFormat, header);
	m_headerBackground = std::make_shared<UIRectangle>();
	m_bodybackground = std::make_shared<UIRectangle>();

	setUIPosition(position);

	m_header->setColor(UIPalette::GameUI::SectionHeaderText);

	m_headerBackground->setVerticalFillGradient(UIPalette::GameUI::SectionHeaderFadeBegin, UIPalette::GameUI::SectionHeaderFadeEnd);
	m_headerBackground->setSolidOutline(UIPalette::GameUI::SectionOutline, m_outlineThickness);
	m_headerBackground->setRoundness(5.0f);

	m_bodybackground->setSolidFillColor(UIPalette::GameUI::SectionBackground);
	m_bodybackground->setSolidOutline(UIPalette::GameUI::SectionOutline, m_outlineThickness);
	m_bodybackground->setRoundness(5.0f);
}
