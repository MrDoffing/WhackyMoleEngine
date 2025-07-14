#include "pch.h"
#include "UIButton.h"
#include "ShapeLib_Utility.h"
#include "Controls.h"

std::unique_ptr<Sound> UIButton::m_hoverSound;
std::unique_ptr<Sound> UIButton::m_clickSound;

bool UIButton::checkMouseIntersection()
{
	if (!isVisible())
		return false;
	if (m_hitbox.get() == nullptr)
		return false;
	return m_hitbox->checkMouseIntersection();
}

bool UIButton::checkPlayingAnimation()
{
	return m_playingPressAnimation;
}

void UIButton::setEdgeIndentation(float indentTopLeft, float indentTopRight, float indentBottomLeft, float indentBottomRight)
{
	m_indentTopLeft = indentTopLeft;
	m_indentTopRight = indentTopRight;
	m_indentBottomLeft = indentBottomLeft;
	m_indentBottomRight = indentBottomRight;
}

void UIButton::setEdgeRoundess(float radius, size_t quality)
{
	m_edgeRadius = radius;
	m_edgeQuality = quality;
}

void UIButton::setShadowOffset(float shadowOffset)
{
	m_shadowOffset = shadowOffset;
}

void UIButton::setText(std::shared_ptr<TextFormat> textFormat, std::wstring text)
{
	m_text = text;
	m_textFormat = textFormat;
}

void UIButton::updateText(std::wstring text)
{
	m_textUI->setText(text);
}

void UIButton::setColor(Color front, Color shadow, Color text)
{
	m_frontColor = front;
	m_shadowColor = shadow;
	m_textColor = text;
}

void UIButton::init()
{
	UIComponent::clearChildren(); // reset

	D2D1_RECT_F rect = UIComponent::getLocalRect();
	float2 pos(rect.left, rect.top);
	float2 size(rect.right - rect.left, rect.bottom - rect.top);

	const std::vector<float2> shape = ShapeLib::Utility::roundify({
			float2(rect.left + m_indentTopLeft, rect.top),
			float2(rect.right - m_indentTopRight, rect.top),
			float2(rect.right - m_indentBottomRight, rect.bottom),
			float2(rect.left + m_indentBottomLeft, rect.bottom),
		}, m_edgeRadius, m_edgeQuality);

	if (m_shadowOffset > 0.f) { // background shadow
		std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
		UIComponent::addChild(node);
		node->setTranslation(0, m_shadowOffset);
		node->setSolidFillColor(m_shadowColor);
		node->createShape(shape);
		m_hitbox = node;
	}
	{ // container for front and text
		std::shared_ptr<UIGroup> frontGroup = std::make_shared<UIGroup>();
		UIComponent::addChild(frontGroup);
		m_frontGroup = frontGroup;
		{ // front
			std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
			frontGroup->addChild(node);
			node->setSolidFillColor(m_frontColor);
			node->createShape(shape);
			m_front = node;
		}
		if (m_text != L"" && m_textFormat) { // text
			std::shared_ptr<Text> node = std::make_shared<Text>(
				GridPosition(rect),
				m_textFormat,
				m_text);
			frontGroup->addChild(node);
			node->setColor(m_textColor);
			m_textUI = node;
		}
	}
	m_interpolatedFrontColor = m_frontColor;
}

void UIButton::updateInteraction(double dt)
{
	// Positioning
	if (Controls::usingGamePad()) {
		if (m_hover) {
			if (m_hoverSound->isPlaying()) {
				m_hoverSound->stop();
			}

			m_hoverSound->play();
			m_hitbox->setSolidOutline(m_OutlineColor, m_outlineThickness);
		}
		else {
			m_hitbox->setSolidOutline(m_OutlineColor, 0.0f);
		}
	}
	else
	{
		m_hover = checkMouseIntersection();
		if (m_hover) {
			if (m_hoverSound->isPlaying()) {
				m_hoverSound->stop();
			}

			m_hoverSound->play();
		}
		m_hitbox->setSolidOutline(m_OutlineColor, 0.0f);
	}

	if (m_hover && Controls::controlPressed(Controls::CONFIRM)) {
		m_playingPressAnimation = true;
	}
	bool isPressed = (m_pressed || m_playingPressAnimation);
	float2 pos = m_frontGroup->getTranslation();
	float desiredYPos = (isPressed ? m_shadowOffset : (m_hover ? m_shadowOffset / 2 : 0.f));
	pos.y = SmoothInterpolate(pos.y, desiredYPos, 8.f, dt);
	m_frontGroup->setTranslation(pos);

	// Coloring
	float4 color = m_interpolatedFrontColor.getRGBA();
	float4 desiredColor = (isPressed ? m_shadowColor.getRGBA() : m_frontColor.getRGBA());
	color = SmoothInterpolate(color, desiredColor, 8.f, dt);
	m_interpolatedFrontColor = Color(color);
	m_front->setSolidFillColor(m_interpolatedFrontColor);

	// Outline Coloring
	float4 outlineColor = m_interpolatedFrontColor.getRGBA();
	float4 desiredOutlineColor = (isPressed ? m_OutlineColor.getRGBA() : m_OutlineColor.getRGBA());
	color = SmoothInterpolate(outlineColor, desiredOutlineColor, 8.f, dt);
	m_interpolatedOutlineColor = Color(color);
	//m_hitbox->setSolidOutline(m_interpolatedOutlineColor, m_outlineThickness);

	if (m_playingPressAnimation && abs(pos.y - desiredYPos) < 0.001f) {
		m_playingPressAnimation = false;
	}
}

void UIButton::setOutlineThickness(float thickness)
{
	m_outlineThickness = thickness;
}

void UIButton::setPressed(bool state)
{
	m_pressed = state;
	if (m_clickSound->isPlaying()){
		m_clickSound->stop();
	}

	m_clickSound->play();
}

bool UIButton::isPressed() const
{
	return m_pressed;
}

void UIButton::setGamepadHover(bool state)
{
	m_hover = state;
	/*
	if (m_hoverSound->isPlaying()){
		m_hoverSound->stop();
	}

	m_hoverSound->play();
	*/
}

bool UIButton::isHovered() const
{
	return m_hover;
}

UIButton::UIButton(GridPosition position)
{
	UIComponent::setGridPosition(position);

	if (m_hoverSound.get() == nullptr) {
		m_hoverSound = std::make_unique<Sound>();
		m_hoverSound->setSound("button_hover");
		m_hoverSound->setEffects(false);
	}

	if (m_clickSound.get() == nullptr) {
		m_clickSound = std::make_unique<Sound>();
		m_clickSound->setSound("button_click");
		m_clickSound->setEffects(false);
	}
}
