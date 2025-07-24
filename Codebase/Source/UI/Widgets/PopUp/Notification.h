#pragma once
#include "UIComponent.h"
#include "Text.h"

class Notification : public UIComponent
{
private:
	D2D1_RECT_F m_titleBackground;
	D2D1_RECT_F m_background;
	Text m_title;
	Text m_text;

	float m_titlebarHeight = 30.0f;
	float m_padding = 5.0f;

	// Logic
	float m_timeVisiable = 20.0f;
	float m_opacity = 0.0f;
	bool m_fade = true;

	// Color
	Color m_backgroundColor;
	Color m_titleBackgroundColor;

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	Notification(GridPosition position = GridPosition(), std::wstring title = L"", std::wstring text = L"", float secondsVisiable = 20.0f)  noexcept;
	virtual ~Notification() = default;

	void setTitleFormat(std::shared_ptr<TextFormat> textFormat);
	void setTextFormat(std::shared_ptr<TextFormat> textFormat);
	void setText(std::wstring text);
	void setTitle(std::wstring title);
	void setOpacity(float alpha);
	void setTimeVisiable(float seconds);

	void setFade(bool willFade);

	float getOpacity() const;
	bool isFinished() const;

	void updateTimeVisiable(float dt);
};