#include "pch.h"
#include "UIButton.h"
#include "ShapeLib_Utility.h"
#include "Controls.h"
#include "Localization.h"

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

	if (m_shadowOffset > 0.f)
	{ // background shadow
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
		if (m_text != L"" && m_textFormat)
		{ // text
			m_textUI->setUIPosition(UIPosition(
				m_UIPosition.getLeftEdge() + m_textIndentLeft,
				m_UIPosition.getTopEdge() + m_textIndentTop,
				m_UIPosition.getRightEdge() - m_textIndentRight,
				m_UIPosition.getBottomEdge() - m_textIndentBottom));
			m_textUI->setFormat(m_textFormat);
			m_textUI->setText(m_text);
			m_textUI->setColor(m_textColor);
			frontGroup->addChild(m_textUI);
		}
	}
	m_interpolatedShadowColor = m_shadowColor;
	m_interpolatedFrontColor = m_frontColor;
}

void UIButton::_update(float dt)
{
	updateInteraction(dt);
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

void UIButton::setFormat(const UIButton::Format& format)
{
	setTextIndentation(format.textIndentation.left, format.textIndentation.top, format.textIndentation.right, format.textIndentation.bottom);
	setEdgeIndentation(format.edgeIndentation.left, format.edgeIndentation.top, format.edgeIndentation.right, format.edgeIndentation.bottom);
	setEdgeRoundess(format.edgeRoundness, format.edgeRoundnessQuality);
	setShadowOffset(format.shadowOffset);
	setColor(format.colorFront, format.colorShadow, format.colorText);
	setOutlineThickness(format.outlineThickness);
}

void UIButton::setTextIndentation(float indentLeft, float indentTop, float indentRight, float indentBottom)
{
	m_textIndentLeft = indentLeft;
	m_textIndentTop = indentTop;
	m_textIndentRight = indentRight;
	m_textIndentBottom = indentBottom;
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
	m_text = Localization::toButtonCase(text);
	m_textFormat = textFormat;
	m_textUI->setFormat(m_textFormat);
	m_textUI->setText(m_text);
}

void UIButton::updateText(std::wstring text)
{
	m_text = Localization::toButtonCase(text);
	if (m_textUI) {
		m_textUI->setText(m_text);
	}
}

void UIButton::setColor(Color front, Color shadow, Color text)
{
	m_frontColor = front;
	m_shadowColor = shadow;
	m_textColor = text;
}

void UIButton::scaleTextToFit()
{
	UIPosition tempPos = m_UIPosition;

	float2 textMetrics = m_textUI->getTextMetrics();
	float2 defaultSize = m_UIPosition.getSize();
	float2 size = float2((m_hover ? (std::max)(defaultSize.x, textMetrics.x) : defaultSize.x), (m_hover ? (std::max)(defaultSize.y, textMetrics.y) : defaultSize.y));
	tempPos.setSize(size);

	//setUIPosition(uiPos);
	m_textUI->setUIPosition(tempPos);
}

void UIButton::scaleRectToFitText()
{
	const UIPosition pos = getUIPosition();
	float2 inheritedSize = m_textUI->getTextMetrics() + float2(m_textIndentLeft + m_textIndentRight, m_textIndentTop + m_textIndentBottom);
	setUIPosition(UIPosition(pos.getPosition(), inheritedSize, pos.getHorizontalAlignment(), pos.getVerticalAlignment()));
}

void UIButton::init()
{
	refreshUI();
}
/*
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

	if (m_shadowOffset > 0.f)
	{ // background shadow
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
		if (m_text != L"" && m_textFormat)
		{ // text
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
	m_interpolatedShadowColor = m_shadowColor;
	*/

void UIButton::updateInteraction(float dt)
{
	//Display outline for controller only when hover
	if (Controls::usingGamePad() && this->isControllerSelected())
	{
		setHover(true);
		m_hitbox->setSolidOutline(m_OutlineColor, m_outlineThickness);
		checkControllerSelection();
	}
	else
	{
		//check mouse interaction
		if ((!m_hover && checkMouseIntersection()) || (m_hover && !checkMouseIntersection()))
		{
			setHover(checkMouseIntersection());
		}
		m_hitbox->setSolidOutline(m_OutlineColor, 0.0f);
	}

	//Press animation
	if (m_pressed)
	{
		m_playingPressAnimation = true;
	}
	float speed = 1.0f;
	bool isPressed = (m_pressed || m_playingPressAnimation);
	float2 pos = m_frontGroup->getTranslation();
	float desiredYPos = (isPressed ? m_shadowOffset : (m_hover ? m_shadowOffset / 2 : 0.f));
	pos.y = SmoothInterpolate(pos.y, desiredYPos, 8.f, dt * speed);
	m_frontGroup->setTranslation(pos);

	// Ensure background shadow and text reflect current theme colors
	if (m_hitbox)
	{
		float4 shadow = m_interpolatedShadowColor.getRGBA();
		float4 desiredShadow = m_shadowColor.getRGBA();
		shadow = SmoothInterpolate(shadow, desiredShadow, 8.f, dt);
		m_interpolatedShadowColor = Color(shadow);
		m_hitbox->setSolidFillColor(m_interpolatedShadowColor);
	}
	if (m_textUI)
	{
		m_textUI->setColor(m_textColor);
	}

	// Coloring
	float4 color = m_interpolatedFrontColor.getRGBA();
	float4 desiredColor = (isPressed ? m_shadowColor.getRGBA() : m_frontColor.getRGBA());
	color = SmoothInterpolate(color, desiredColor, 8.f, dt * speed);
	m_interpolatedFrontColor = Color(color);
	m_front->setSolidFillColor(m_interpolatedFrontColor);

	if (m_playingPressAnimation && abs(pos.y - desiredYPos) < 0.6f /*0.001f*/) // Quick fix since waiting for zero took to long
	{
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
	bool changedToPressed = (state && !m_pressed);
	m_pressed = state;
	if (m_pressed)
	{
		if (changedToPressed)
		{
			if (m_clickSound->isPlaying())
			{
				m_clickSound->stop();
			}
			m_clickSound->play();
		}
	}
}

bool UIButton::isPressed() const
{
	return m_pressed;
}

bool UIButton::checkPressed(Controls::ControlFunction controlFunction)
{
	bool pressed = false;
	if (isPressed() && checkPlayingAnimation() == false) {
		pressed = true;
		setPressed(false);
	}
	else if (isHovered() && Controls::controlReleased(controlFunction)) {
		setPressed(true);
	}
	return pressed;
}

void UIButton::setHover(bool state)
{
	if (m_lastHoverState == state)
		return;
	m_lastHoverState = state;
	m_hover = state;
	if (m_hover)
	{
		if (m_hoverSound->isPlaying())
		{
			m_hoverSound->stop();
		}

		m_hoverSound->play();
		m_textUI->setLineBreakFormat(LineBreakFormat::Wrapping);
	}
	else
	{
		m_textUI->setLineBreakFormat(LineBreakFormat::Truncating);
	}
	scaleTextToFit();
	m_textUI->refreshUI();
}

bool UIButton::isHovered() const
{
	return m_hover;
}

UIButton::UIButton(UIPosition position)
{
	UIComponent::setUIPosition(position);

	if (m_hoverSound.get() == nullptr)
	{
		m_hoverSound = std::make_unique<Sound>();
		m_hoverSound->setSound("button_hover");
		m_hoverSound->setEffects(false);
	}

	if (m_clickSound.get() == nullptr)
	{
		m_clickSound = std::make_unique<Sound>();
		m_clickSound->setSound("button_click");
		m_clickSound->setEffects(false);
	}

	//To measure text we need a text object already
	m_textUI = std::make_shared<Text>();
	m_textUI->setLineBreakFormat(LineBreakFormat::Truncating);
}
