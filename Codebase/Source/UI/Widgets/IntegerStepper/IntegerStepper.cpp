#include "pch.h"
#include "IntegerStepper.h"

void IntegerStepper::onRectChange(const D2D1_RECT_F& rect)
{
	float height = rect.bottom - rect.top;
	float buttonSize = height;

	m_descriptor->setGridPosition(GridPosition(rect.left - m_descriptionOffset, rect.top, rect.left, rect.bottom));

	m_decrementButton->setGridPosition(GridPosition(rect.left, rect.top, rect.left + buttonSize, rect.bottom));

	m_incrementButton->setGridPosition(GridPosition(rect.right - buttonSize, rect.top, rect.right, rect.bottom));

	m_backgroundRect = D2D1::RectF(rect.left + buttonSize + PADDING, rect.top, rect.right - buttonSize - PADDING, rect.bottom);

	m_textValue->setGridPosition(m_backgroundRect);

}

void IntegerStepper::draw(const D2D1::Matrix3x2F& transform) {
	m_descriptor->render(transform);
	m_decrementButton->render(transform);
	m_incrementButton->render(transform);

	Graphics2D::SetTransform(transform);
	UIComponent::setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
	Graphics2D::FillRoundedRectangle(D2D1::RoundedRect(m_backgroundRect, BACKGROUND_ROUNDING, BACKGROUND_ROUNDING), m_brush.Get());

	UIComponent::setBrush(m_backgroundOutlineColor.m_color, m_backgroundOutlineColor.m_opacity);
	Graphics2D::DrawRoundedRectangle(D2D1::RoundedRect(m_backgroundRect, BACKGROUND_ROUNDING, BACKGROUND_ROUNDING), m_brush.Get(), OUTLINE_THICKNESS);

	m_textValue->render(transform);
}

void IntegerStepper::updateInteraction()
{
	if (m_decrementButton->checkMouseClick()) {
		setValue(m_value - 1);
	}

	if (m_incrementButton->checkMouseClick()) {
		setValue(m_value + 1);
	}
}

IntegerStepper::IntegerStepper(
	GridPosition position,
	std::shared_ptr<TextFormat> descriptorTextformat,
	std::wstring description,
	int defaultValue,
	int minValue,
	int maxValue,
	float descriptionOffset) :
	m_minValue(minValue),
	m_maxValue(maxValue),
	m_descriptionOffset(descriptionOffset)
{
	D2D1_RECT_F rect = position.getPosition();
	float height = rect.bottom - rect.top;
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", height * 0.75f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_descriptor = std::make_shared<Text>(GridPosition(), descriptorTextformat, description);
	m_decrementButton = std::make_shared<Button>(GridPosition(), textFormat, L"-");
	m_incrementButton = std::make_shared<Button>(GridPosition(), textFormat, L"+");
	m_textValue = std::make_shared<Text>(GridPosition(), textFormat, description);

	setGridPosition(position);

	setValue(defaultValue);

	UINode::addChild(m_descriptor, false);
	UINode::addChild(m_decrementButton, false);
	UINode::addChild(m_incrementButton, false);
	UINode::addChild(m_textValue, false);
}

void IntegerStepper::setValue(int value)
{
	m_value = Clamp(value, m_minValue, m_maxValue);
	m_textValue->setText(std::to_wstring(m_value));
}

int IntegerStepper::getValue() const
{
	return m_value;
}
