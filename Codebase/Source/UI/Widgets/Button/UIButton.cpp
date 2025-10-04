#include "pch.h"
#include "UIButton.h"
#include "ShapeLib_Utility.h"
#include "Controls.h"

std::unique_ptr<Sound> UIButton::m_hoverSound;
std::unique_ptr<Sound> UIButton::m_clickSound;

void UIButton::refreshUI()
{
	UIComponent::clearChildren(); // reset
	D2D1_RECT_F rect = m_UIPosition.getRect();
	const std::vector<float2> shape = ShapeLib::Utility::roundify({
			float2(m_UIPosition.getLeftEdge() + m_indentTopLeft, m_UIPosition.getTopEdge()),			//top left
			float2((m_UIPosition.getRightEdge()) - m_indentTopRight, m_UIPosition.getTopEdge()),		//top right
			float2((m_UIPosition.getRightEdge()) - m_indentBottomRight, m_UIPosition.getBottomEdge()),	//bottom right
			float2(m_UIPosition.getLeftEdge() + m_indentBottomLeft, m_UIPosition.getBottomEdge()),		//bottom left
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
			m_textUI->setUIPosition(rect);
			m_textUI->setFormat(m_textFormat);
			m_textUI->setText(m_text);
			m_textUI->setColor(m_textColor);
			frontGroup->addChild(m_textUI);
		}
	}
	m_interpolatedFrontColor = m_frontColor;
}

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
	m_textUI->setFormat(m_textFormat);
	m_textUI->setText(m_text);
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
	refreshUI();
}

void UIButton::updateInteraction(float dt)
{
	//Display outline for controller only when hover
	if (isControllerSelected()) {
		//if selected show outline
		m_hitbox->setSolidOutline(m_OutlineColor, m_outlineThickness);
		checkControllerSelection();
	}
	else {
		//otherwise check mouse interaction
		m_hitbox->setSolidOutline(m_OutlineColor, 0.0f);
		if ((!m_hover && checkMouseIntersection()) || (m_hover && !checkMouseIntersection())) {
			setHover(checkMouseIntersection());
		}
		m_hitbox->setSolidOutline(m_OutlineColor, 0.0f);
	}

	//Check for press
	if (isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		setPressed(true);
	}

	//Display outline for controller only when hover
	/*
	if (Controls::usingGamePad()) {
		if (m_hover) {
			m_hitbox->setSolidOutline(m_OutlineColor, m_outlineThickness);
		}
		else {
			m_hitbox->setSolidOutline(m_OutlineColor, 0.0f);
		}
	}
	//Do check mouse interaction more mose only
	else
	{
		//We only do this because we want to hover sound to only play when something changes
		if ((!m_hover && checkMouseIntersection()) || (m_hover && !checkMouseIntersection())) {
			setHover(checkMouseIntersection());
		}
		m_hitbox->setSolidOutline(m_OutlineColor, 0.0f);
	}
	*/

	//Press animation
	if (m_pressed) {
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

	if (m_playingPressAnimation && abs(pos.y - desiredYPos) < 0.001f) {
		m_playingPressAnimation = false;
	}
}

float2 UIButton::getButtonTextMetrics()
{
	return m_textUI->getTextMetrics();
}

void UIButton::setOutlineThickness(float thickness)
{
	m_outlineThickness = thickness;
}

void UIButton::setPressed(bool state)
{
	if (!m_pressed && state) {
		if (m_clickSound->isPlaying()) {
			m_clickSound->stop();
		}

		m_clickSound->play();
	}
	m_pressed = state;
}

bool UIButton::isPressed() const
{
	return m_pressed;
}

void UIButton::setHover(bool state)
{
	setControllerSelected(state);
	m_hover = state;
	if (m_hover) {
		if (m_hoverSound->isPlaying()) {
			m_hoverSound->stop();
		}

		m_hoverSound->play();
	}
}

bool UIButton::isHovered() const
{
	return m_hover;
}

UIButton::UIButton(UIPosition position)
{
	UIComponent::setUIPosition(position);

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

	//To measure text we need a text object already
	m_textUI = std::make_shared<Text>();
}
