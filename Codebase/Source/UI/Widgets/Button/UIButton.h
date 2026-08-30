#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "UIShape.h"
#include "Sound.h"
#include "Text.h"
#include "Controls.h"

class UIButton : public UIComponent
{
public:
	struct Format {
		UIRect textIndentation;
		UIRect edgeIndentation;
		float edgeRoundness = 5.f;
		size_t edgeRoundnessQuality = 8u;
		float shadowOffset = 0.f;
		Color colorFront;
		Color colorShadow;
		Color colorText;
		float outlineThickness = 0.f;
	};
private:
	float m_textIndentLeft = 0.f;
	float m_textIndentTop = 0.f;
	float m_textIndentRight = 0.f;
	float m_textIndentBottom = 0.f;

	float m_indentTopLeft = 0.f;
	float m_indentTopRight = 0.f;
	float m_indentBottomLeft = 0.f;
	float m_indentBottomRight = 0.f;

	float m_edgeRadius = 0.f;
	size_t m_edgeQuality = 0;

	float m_shadowOffset = 5.f;

	float m_outlineThickness = 9.f;

	Color m_frontColor = Color(float3(0.5f), 1.f);
	Color m_shadowColor = Color(float3::Zero, 1.f);
	Color m_textColor = Color(0xffffff, 1.f);
	Color m_OutlineColor = Color(0xffffff, 1.0f);

	std::wstring m_text;
	std::shared_ptr<TextFormat> m_textFormat;

	std::shared_ptr<UIGroup> m_frontGroup;
	std::shared_ptr<UIShape> m_hitbox;
	std::shared_ptr<UIShape> m_front;
	std::shared_ptr<Text> m_textUI;
	bool m_hover = false;
	bool m_pressed = false;
	Color m_interpolatedFrontColor;
	Color m_interpolatedShadowColor;
	Color m_interpolatedOutlineColor;

	bool m_playingPressAnimation = false;

	// Sound
	static std::unique_ptr<Sound> m_hoverSound;
	static std::unique_ptr<Sound> m_clickSound;

	//Scaling
	bool m_lastHoverState = false;

private:
	void refreshUI() override;
	void draw(const D2D1::Matrix3x2F& transform) override {};
	void _update(float dt) override;
public:
	UIButton(UIPosition position = UIPosition());

	bool checkMouseIntersection() override;
	bool checkPlayingAnimation();

	void setFormat(const Format& format);

	void setTextIndentation(float indentLeft, float indentTop, float indentRight, float indentBottom);
	void setEdgeIndentation(float indentTopLeft, float indentTopRight, float indentBottomLeft, float indentBottomRight);
	void setEdgeRoundess(float radius = 5.f, size_t quality = 8);
	void setShadowOffset(float shadowOffset);
	void setText(std::shared_ptr<TextFormat> textFormat, std::wstring text);
	void updateText(std::wstring text);
	void setColor(Color front, Color shadow, Color text = Color(float3::One, 1.f));
	void setOutlineThickness(float thickness);
	void scaleTextToFit();
	/* Resizes the button width and height to fit text.
	   Keeps position and alignment.
	   Takes into account the text, font and text indentation. */
	void scaleRectToFitText();
	void init();

	void updateInteraction(float dt);
	float2 getButtonTextMetrics();

	void setPressed(bool state);
	bool isPressed() const;
	bool checkPressed(Controls::ControlFunction controlFunction);

	void setHover(bool state);
	bool isHovered() const;
};