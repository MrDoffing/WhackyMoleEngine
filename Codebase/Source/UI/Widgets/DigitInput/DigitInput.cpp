#include "pch.h"
#include "DigitInput.h"
#include "UIPalette.h"

void DigitInput::draw(const D2D1::Matrix3x2F& transform)
{
}

void DigitInput::onRectChange(const D2D1_RECT_F& rect)
{
}

void DigitInput::setSelection(int selection)
{
	if (m_selectedDigit == selection)
		return; // do nothing if already selected
	if (selection != -1 && (selection < 0 || selection >= m_digitCount))
		return; // out of range, do nothing

	// reset previous digit selection
	if (m_selectedDigit != -1) {
		std::shared_ptr<Digit> selectedDigit = m_digits[m_selectedDigit];
		selectedDigit->getText()->setVisibility(true);
	}
	// select digit
	m_selectedDigit = selection;
	if (m_selectedDigit == -1) {
		m_flashTimer = 0.f;
	}
}

int DigitInput::getInput() const
{
	int ret = 0;
	for (size_t i = 0; i < m_digits.size(); i++)
		ret += m_digits[i]->getValue() * (int)pow(10, m_digits.size() - i - 1);
	return ret;
}

void DigitInput::updateInteraction(double dt)
{
	// handle digit hovering
	int hoveringIndex = -1;
	for (size_t i = 0; i < m_digits.size(); i++)
	{
		bool hovering = m_digits[i]->getBackground()->checkMouseIntersection();
		bool selected = (m_selectedDigit == i);
		Color outlineColor = UIPalette::Purple; // default outline color
		if (selected)
			outlineColor = UIPalette::CarrotOrange; // selected outline color
		else if (hovering)
			outlineColor = UIPalette::White; // hovered outline color
		m_digits[i]->getBackground()->getOutlineBrush().setSolidColor(outlineColor);
		if (hovering)
			hoveringIndex = (int)i;
	}
	if (IO::mousePressed(IO::LEFT)) {
		// handle selection
		setSelection(hoveringIndex);
	}
	// update selected digit
	if (m_selectedDigit != -1) {
		// flash animation
		m_flashTimer += (float)dt;
		if (m_flashTimer >= m_flashDuration) {
			m_flashTimer -= m_flashDuration;
			// toggle text visibility
			std::shared_ptr<Digit> selectedDigit = m_digits[m_selectedDigit];
			bool visibility = selectedDigit->getText()->isVisible();
			selectedDigit->getText()->setVisibility(!visibility);
		}
		// value update
		int pressedKeyValue = IO::getKeyAsInteger(IO::checkKeyPress());
		if (pressedKeyValue != -1) {
			// set new value
			std::shared_ptr<Digit> selectedDigit = m_digits[m_selectedDigit];
			selectedDigit->setValue(pressedKeyValue);
			// jump to next digit
			int nextSelection = m_selectedDigit + 1;
			setSelection(nextSelection < m_digitCount ? nextSelection : -1);
		}
	}
}

DigitInput::DigitInput(size_t digitCount, float height) :
	m_digitCount(digitCount),
	m_height(height)
{
	float2 digitSize(m_height * WIDTH_RATIO, m_height);
	m_digitRect = D2D1::RectF(0, 0, digitSize.x, digitSize.y);
	float digitPadding = digitSize.x * DIGIT_PADDING_FACTOR;
	float roundess = digitSize.x * DIGIT_BACKGROUND_ROUNDING_FACTOR * 0.5f;

	// center bounding region
	float2 fullSize(digitSize.x * m_digitCount + digitPadding * (m_digitCount - 1), digitSize.y);
	D2D1_RECT_F fullRect = D2D1::RectF(0, 0, fullSize.x, fullSize.y);
	setGridPosition(GridPosition(fullRect));

	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(L"Blogger Sans", m_height * TEXT_SIZE_FACTOR);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	UINode::clearChildren();
	m_digits.resize(m_digitCount);
	for (size_t i = 0; i < m_digits.size(); i++)
	{
		m_digits[i] = std::make_shared<Digit>(GridPosition(m_digitRect), descriptiveTextFormat);
		m_digits[i]->getBackground()->setRoundness(roundess);
		m_digits[i]->getBackground()->getFillBrush().setSolidColor(UIPalette::DarkPurple);
		m_digits[i]->getBackground()->getOutlineBrush().setSolidColor(UIPalette::Purple);
		m_digits[i]->getBackground()->setOutlineThickness(2.5f);
		m_digits[i]->setTranslation((float)i * (digitSize.x + digitPadding), 0);
		UINode::addChild(m_digits[i]);
	}
}
