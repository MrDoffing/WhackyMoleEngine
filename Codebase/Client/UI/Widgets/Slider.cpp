#include "pch.h"
#include "Slider.h"

// Calculates the current value based on what percentage of the slider is filled
void Slider::updateCurrentValue()
{
	// Calculate if we need to compensate for the button width
	float filledBoxRight = (float)IO::get()->getMouseCoordinates().x;
	if (filledBoxRight > m_sliderBox.rect.right - this->m_buttonWidth) {
		filledBoxRight = m_sliderBox.rect.right;
	}
	else if (filledBoxRight < m_sliderBox.rect.left + this->m_buttonWidth)
	{
		filledBoxRight = m_sliderBox.rect.left;
	}

	// Calculate the current percentage of the slider
	float sliderWidth = this->m_sliderBox.rect.right - this->m_sliderBox.rect.left;
	float filledWidth = filledBoxRight - this->m_filledBox.rect.left;
	this->m_currentPercentage = (filledWidth / sliderWidth);

	// Calculate slider range and value
	this->m_range = this->m_maxValue - this->m_minValue;
	float currentValue = m_currentPercentage * this->m_range;
	this->m_sliderValue = static_cast<UINT>(this->m_minValue + currentValue);
}

// For updating the filled rectangle when the player is holding the slider
void Slider::updateFilledBox()
{
	// calculate based on mouse positon how slider should be changed.
	// cap it if it goes beyond the slider.
	float filledBoxRight = (float)IO::get()->getMouseCoordinates().x;
	if (filledBoxRight > m_sliderBox.rect.right - this->m_buttonWidth) {
		filledBoxRight = m_sliderBox.rect.right - this->m_buttonWidth;
	}
	else if (filledBoxRight < m_sliderBox.rect.left + this->m_buttonWidth)
	{
		filledBoxRight = m_sliderBox.rect.left + this->m_buttonWidth;
	}

	// update filled now based on the mouse positon.
	this->m_filledBox = D2D1::RoundedRect(D2D1::RectF(
		m_sliderBox.rect.left,
		m_sliderBox.rect.top,
		filledBoxRight,
		m_sliderBox.rect.bottom),
		5.0f, 
		5.0f
	);
}

// For updating the text object with new values and position
void Slider::updateSliderText()
{
	this->m_currentText->changeText(std::to_wstring(m_sliderValue));

	this->m_currentText->changePosition(
		this->m_filledBox.rect.right - (this->m_sliderWidth * 0.05f),
		this->m_filledBox.rect.right + (this->m_sliderWidth * 0.05f),
		this->m_filledBox.rect.top - (this->m_sliderWidth * 0.07f),
		this->m_filledBox.rect.top - (this->m_sliderWidth * 0.05f)
	);
}

// For updating the position of the button
void Slider::updateButton()
{
	this->m_sliderButton->changeButtonPosition(
		this->m_filledBox.rect.right - this->m_buttonWidth,
		this->m_filledBox.rect.right + this->m_buttonWidth,
		this->m_filledBox.rect.top,
		this->m_filledBox.rect.bottom,
		2.5f
	);
}

Slider::Slider(GridPosition position, IDWriteTextFormat* descriptiveFormat, IDWriteTextFormat* sliderFormat, std::wstring text, float minValue, float maxValue, UINT currentValue, float textDistanceToSlider) noexcept
{
	this->m_mouseHolding = false;
	this->m_minValue = minValue;
	this->m_maxValue = maxValue;
	this->m_sliderValue = currentValue;
	this->m_range = this->m_maxValue - this->m_minValue;
	this->m_currentPercentage = static_cast<float>(this->m_sliderValue) / this->m_maxValue;
	this->m_gridPosition = position;

	this->m_sliderBox = D2D1::RoundedRect(this->m_gridPosition.getPosition(), 5.0f, 5.0f);
	this->m_sliderWidth = this->m_sliderBox.rect.right - this->m_sliderBox.rect.left;
	this->m_sliderHeight = this->m_sliderBox.rect.bottom - this->m_sliderBox.rect.top;
	this->m_filledBox = D2D1::RoundedRect(D2D1::RectF(
		this->m_sliderBox.rect.left,
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.left + (this->m_sliderWidth * this->m_currentPercentage),
		this->m_sliderBox.rect.bottom), 
		5.0f, 
		5.0f
	);

	this->m_buttonWidth = (this->m_sliderWidth * 0.02f);
	this->m_sliderButton = std::unique_ptr<Button>(
		new Button(
			GridPosition(
				this->m_filledBox.rect.right + m_buttonWidth,
				this->m_filledBox.rect.right - m_buttonWidth,
				this->m_filledBox.rect.top,
				this->m_filledBox.rect.bottom),
			descriptiveFormat, 
			L"", 
			10.0f,
			2.5f)
		);
	this->m_sliderButton->changeGridPositionType(this->m_gridPosition.getGridPositionType());

	this->m_textDistance = textDistanceToSlider;
	this->m_currentTextDistance = this->m_textDistance;
	this->m_descriptiveText = std::unique_ptr<Text>(new Text(GridPosition(
		this->m_sliderBox.rect.left - this->m_currentTextDistance,
		this->m_sliderBox.rect.left - 10.0f,
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.bottom),
		descriptiveFormat,
		text)
		);
	this->m_descriptiveText->changeGridPositionType(this->m_gridPosition.getGridPositionType());

	this->m_minText = std::unique_ptr<Text>(new Text(GridPosition(
		this->m_sliderBox.rect.left - 2.5f,
		this->m_sliderBox.rect.left + 15.0f,
		this->m_sliderBox.rect.bottom,
		this->m_sliderBox.rect.bottom + 25.0f),
		sliderFormat,
		std::to_wstring((UINT)m_minValue))
		);
	this->m_minText->changeGridPositionType(this->m_gridPosition.getGridPositionType());

	this->m_maxText = std::unique_ptr<Text>(new Text(GridPosition(
		this->m_sliderBox.rect.right - 25.0f,
		this->m_sliderBox.rect.right,
		this->m_sliderBox.rect.bottom,
		this->m_sliderBox.rect.bottom + 25.0f),
		sliderFormat,
		std::to_wstring((UINT)m_maxValue))
		);
	this->m_maxText->changeGridPositionType(this->m_gridPosition.getGridPositionType());

	this->m_currentText = std::unique_ptr<Text>(new Text(GridPosition(
		this->m_filledBox.rect.right - (this->m_sliderWidth * 0.05f),
		this->m_filledBox.rect.right + (this->m_sliderWidth * 0.05f),
		this->m_filledBox.rect.top - (this->m_sliderWidth * 0.07f),
		this->m_filledBox.rect.top - (this->m_sliderWidth * 0.05f)),
		sliderFormat,
		std::to_wstring(m_sliderValue))
		);
	this->m_currentText->changeGridPositionType(this->m_gridPosition.getGridPositionType());

	this->m_sliderButton->changeButtonColor(Color(0x0b8a8f, 1.0f), Color(0x0b8a8f, 1.0f), Color(0x0b5e65, 1.0f));
	this->m_sliderColor.m_color = 0xffffff;
	this->m_sliderColor.m_opacity = 1.0f;

	this->m_filledColor.m_color = 0x91db69;
	this->m_filledColor.m_opacity = 1.0;
}

bool Slider::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_sliderBox.rect.left
		&& IO::get()->getMouseCoordinates().x < m_sliderBox.rect.right
		&& IO::get()->getMouseCoordinates().y > m_sliderBox.rect.top
		&& IO::get()->getMouseCoordinates().y < m_sliderBox.rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

// Returns true then player is done with using slider slider, otherwise returns false.
bool Slider::checkMouseHold()
{
	if ((IO::get()->mouseDown(IO::MouseButton::LEFT) && checkMouseHover()) || m_mouseHolding)
	{
		updateFilledBox();
		updateCurrentValue();
		updateButton();
		updateSliderText();
		m_mouseHolding = true;
	}

	if (m_mouseHolding && IO::get()->mouseReleased(IO::MouseButton::LEFT))
	{
		// Player has decided what slider value they want
		m_mouseHolding = false;
		return true;
	}
	// Player is still deciding or not interacting with the slider
	return false;
}

void Slider::changeSliderColor(Color baseColor)
{
	this->m_sliderColor = baseColor;
}

void Slider::changeFilledSliderColor(Color baseColor)
{
	this->m_filledColor = baseColor;
}

void Slider::changeButtonColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_sliderButton->changeButtonColor(baseColor, hoverColor, clickColor);
}

void Slider::changeDescriptiveTextFormat(IDWriteTextFormat* format)
{
	this->m_descriptiveText->changeFormat(format);
}

void Slider::changeSliderTextFormat(IDWriteTextFormat* format)
{
	this->m_minText->changeFormat(format);
	this->m_maxText->changeFormat(format);
	this->m_currentText->changeFormat(format);
}

void Slider::ChangeText(std::wstring text)
{
	this->m_descriptiveText->changeText(text);
}

UINT Slider::getSliderValue() const
{
	return m_sliderValue;
}

D2D1_RECT_F Slider::getPosition() const
{
	return m_sliderBox.rect;
}

void Slider::scale()
{
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->m_buttonWidth = (this->m_sliderWidth * 0.02f);
	this->m_currentTextDistance = this->m_textDistance * this->m_currentScale;
	this->update();
}

// For now we currently do not have scalable UI,
// This will be fixed at a later stage and will happen in this function.
void Slider::update()
{
	// Update the main part of the slider
	this->m_sliderBox = D2D1::RoundedRect(this->m_gridPosition.getPosition(), 5.0f, 5.0f);
	this->m_sliderWidth = this->m_sliderBox.rect.right - this->m_sliderBox.rect.left;
	this->m_sliderHeight = this->m_sliderBox.rect.bottom - this->m_sliderBox.rect.top;
	
	float filledBoxRight = this->m_sliderBox.rect.left + (this->m_sliderWidth * this->m_currentPercentage);
	if (filledBoxRight > m_sliderBox.rect.right - this->m_buttonWidth) {
		filledBoxRight = m_sliderBox.rect.right - this->m_buttonWidth;
	}
	else if (filledBoxRight < m_sliderBox.rect.left + this->m_buttonWidth)
	{
		filledBoxRight = m_sliderBox.rect.left + this->m_buttonWidth;
	}
	this->m_filledBox = D2D1::RoundedRect(D2D1::RectF(
		this->m_sliderBox.rect.left,
		this->m_sliderBox.rect.top,
		filledBoxRight,
		this->m_sliderBox.rect.bottom),
		5.0f,
		5.0f
	);
	this->updateButton();

	// Update all text objects
	this->updateSliderText();
	this->m_descriptiveText->changePosition(
		this->m_sliderBox.rect.left - this->m_currentTextDistance,
		this->m_sliderBox.rect.left - 10.0f,
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.bottom
	);
	this->m_minText->changePosition(
		this->m_sliderBox.rect.left - 2.5f,
		this->m_sliderBox.rect.left + 15.0f,
		this->m_sliderBox.rect.bottom,
		this->m_sliderBox.rect.bottom + 25.0f
	);
	this->m_maxText->changePosition(
		this->m_sliderBox.rect.right - 25.0f,
		this->m_sliderBox.rect.right,
		this->m_sliderBox.rect.bottom,
		this->m_sliderBox.rect.bottom + 25.0f
	);
}

// To ensure everything get's rendered in the correct order, the calls have to be structed in this way.
// 1. Filled box 2. Slider outline 3. Button 4. Text.
void Slider::render() 
{
	this->updateBrush(m_filledColor.m_color, m_filledColor.m_opacity);
	Graphics::getInstance()->get2DRenderTarget()->FillRoundedRectangle(m_filledBox, m_brush.Get());

	m_sliderButton->render();

	this->updateBrush(m_sliderColor.m_color, m_sliderColor.m_opacity);
	Graphics::getInstance()->get2DRenderTarget()->DrawRoundedRectangle(m_sliderBox, m_brush.Get(), 2.0f);

	this->m_descriptiveText->render();
	this->m_minText->render();
	this->m_maxText->render();

	if (checkMouseHover() || m_mouseHolding) 
	{
		this->m_currentText->render();
	}
}
