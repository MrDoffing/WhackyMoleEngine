#pragma once
#include "UIComponent.h"
#include "Text.h"
#include "UIRectangle.h"

class WindowPanel : public UIComponent
{
private:
	std::shared_ptr<Text> m_header;
	std::shared_ptr<UIRectangle> m_headerBackground;
	std::shared_ptr<UIRectangle> m_bodybackground;

	float m_headerHeight;
	bool m_open = true;
	bool m_closable;

	float m_outlineThickness = 2.5f;

private:
	void draw(const D2D1::Matrix3x2F& transform) override;
	void onRectChange(const D2D1_RECT_F& rect) override;

public:
	std::shared_ptr<UIRectangle> getBodyRectangle() const;
	std::shared_ptr<UIRectangle> getHeaderRectangle() const;
	std::shared_ptr<Text> getHeaderText() const;

	void setHeaderGradient(Color colorBegin, Color colorEnd);

	bool isOpen() const;

	void updateinteraction();

	WindowPanel(GridPosition position, std::wstring header, float headerHeight = 50.f, bool closable = false);
};