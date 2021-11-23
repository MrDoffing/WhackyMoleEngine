#pragma once
#include "UIComponent.h"
#include "Text.h"

class Tutorial : public UIComponent
{
private:
	D2D1_RECT_F m_titleBackground;
	D2D1_RECT_F m_background;
	Text m_title;
	Text m_text;

	float m_titlebarHeight = 10.0f;
	float m_padding = 5.0f;

	Color m_backgroundColor;
	Color m_titleBackgroundColor;

	void scale() override;
	void update() override;
	void draw() override;
public:
	Tutorial(GridPosition position = GridPosition(), std::wstring title = L"", std::wstring text = L"")  noexcept;
	virtual ~Tutorial() = default;

	void setTitleFormat(std::shared_ptr<TextFormat> textFormat);
	void setTextFormat(std::shared_ptr<TextFormat> textFormat);
	void setText(std::wstring text);
	void setTitle(std::wstring title);
	void setOpacity(float alpha);
};