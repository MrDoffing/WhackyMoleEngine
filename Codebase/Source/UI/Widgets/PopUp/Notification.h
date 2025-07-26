#pragma once
#include "UIComponent.h"
#include "_UIWidgets.h"

class Notification : public UIComponent
{
private:
	// Constants
	const float m_heightPadding = 10.0f;
	const float m_widthPadding = 10.0f;
	const float m_titleTextPadding = 5.0f;
	const float2 m_iconSize = float2(50.0f, 50.0f);
	const float m_maxTextWidth = 600.0f;

	// UI components
	std::shared_ptr<UIGroup> m_UIRoot;
	std::shared_ptr<UIRectangle> m_titleBackground;
	std::shared_ptr<UIRectangle> m_background;
	std::shared_ptr<Text> m_title;
	std::shared_ptr<Text> m_text;
	std::shared_ptr<TextFormat> m_titleFormat;
	std::shared_ptr<TextFormat> m_textFormat;
	float2 m_titleSize;
	float2 m_textSize;
	std::shared_ptr<SVGLoader> m_icon;

	// Logic
	float m_timeVisiable = 20.0f;
	float m_opacity = 0.0f;
	bool m_fade = true;

	// Color
	Color m_backgroundColor = UIPalette::Purple;
	Color m_outlineColor = UIPalette::CarrotOrange;

	void scale() override;
	void updatePosition();
	void updateTimeVisiable(double dt);
	GridPosition calculateGridPosition(float2 position, std::wstring title, std::shared_ptr<TextFormat> titleFormat, std::wstring text, std::shared_ptr<TextFormat> textFormat);

public:
	Notification(float2 position, std::wstring title = L"", std::wstring text = L"", std::wstring icon = L"Info_icon.svg", float secondsVisiable = 20.0f)  noexcept;
	virtual ~Notification() = default;

	void setPosition(float2 position);
	void setText(std::wstring text);
	void setTitle(std::wstring title);
	void setOpacity(float alpha);
	void setTimeVisiable(float seconds);

	void setFade(bool willFade);

	float getOpacity() const;
	bool isFinished() const;

	void update(double dt);
};