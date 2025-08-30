#pragma once
#include "UIComponent.h"
#include "_UIWidgets.h"

class Notification : public UIComponent
{
public:
	enum NotificationType
	{
		Information,
		Warning,
		Error
	};
private:
	// Constants
	const float m_heightPadding = 10.0f;
	const float m_widthPadding = 10.0f;
	const float m_titleTextPadding = 5.0f;
	const float m_padding = 25.0f;

	const float2 m_notificationSize = float2(400.0f, 250.0f);
	const float2 m_titleBackgroundSize = float2(m_notificationSize.x, 50.0f);
	const float2 m_iconCircleSize = float2(150.0f, 150.0f);
	const float2 m_iconTriangleSize = float2(175.0f, 155.0f);
	const float2 m_iconPadding = float2(m_notificationSize.y - m_titleBackgroundSize.y, m_notificationSize.y - m_titleBackgroundSize.y);
	const float m_fontSize = 32.0f;

	// UI components
	std::shared_ptr<UIGroup> m_UIRoot;
	std::shared_ptr<UIRectangle> m_background;
	std::shared_ptr<UIRectangle> m_colorStrip;
	std::shared_ptr<Text> m_title;
	std::shared_ptr<Text> m_text;
	float2 m_titleSize;
	float2 m_textSize;
	std::shared_ptr<SVGLoader> m_icon;

	NotificationType m_notificationType;

	// Logic
	float m_timeVisiable = 20.0f;
	float m_opacity = 0.0f;
	bool m_fade = true;

	// Color
	Color m_backgroundColor = UIPalette::Notification::Background;
	Color m_colorStripColor = UIPalette::Notification::Infomation;	//Will change in constructor

	void refreshUI() override;
	void updateTimeVisiable(double dt);
	UIPosition calculatePosition(float2 position, std::wstring title, std::shared_ptr<TextFormat> titleFormat, std::wstring text, std::shared_ptr<TextFormat> textFormat);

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