#include "pch.h"
#include "Slider.h"
#include "GamePadHandler.h"

// Calculates the current value based on what percentage of the slider is filled
void Slider::updateCurrentValue()
{
	this->m_sliderValue = this->m_currentPercentage * this->m_range + this->m_minValue;
}

// For updating the filled rectangle when the player is holding the slider
void Slider::updateFilledBox()
{
	this->m_currentPercentage = (static_cast<float>(IO::get()->getMouseCoordinates().x) - (m_sliderBox.rect.left + this->m_buttonWidth)) / (this->m_sliderWidth);
	if (this->m_currentPercentage < 0.0f)
	{
		this->m_currentPercentage = 0.0f;
	}
	else if (this->m_currentPercentage > 1.0f)
	{
		this->m_currentPercentage = 1.0f;
	}
	this->m_filledBox = D2D1::RoundedRect(D2D1::RectF(
		this->m_sliderBox.rect.left,
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.left + ((this->m_sliderWidth * this->m_currentPercentage) + this->m_buttonWidth),
		this->m_sliderBox.rect.bottom),
		5.0f * this->m_currentScale,
		5.0f * this->m_currentScale
	);
}

// For updating the text object with new values and position
void Slider::updateSliderText()
{
	this->m_currentText->changeText(std::to_wstring((UINT)m_sliderValue));

	this->m_currentText->changePosition(
		this->m_filledBox.rect.right - (this->m_sliderWidth * 0.15f),
		this->m_filledBox.rect.right + (this->m_sliderWidth * 0.15f),
		this->m_filledBox.rect.top - (this->m_sliderWidth * 0.15f),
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
		2.5f * this->m_currentScale
	);
}

Slider::Slider(GridPosition position, std::shared_ptr<TextFormat> descriptiveFormat, std::shared_ptr<TextFormat> sliderFormat, std::wstring text, float minValue, float maxValue, float currentValue, float textDistanceToSlider) noexcept
{
	// Define values and state of the slider
	this->m_mouseHolding = false;
	this->m_minValue = minValue;
	this->m_maxValue = maxValue;
	this->m_sliderValue = currentValue;
	this->m_range = this->m_maxValue - this->m_minValue;
	this->m_currentPercentage = (static_cast<float>(this->m_sliderValue) - this->m_minValue) / (this->m_range);
	this->m_gridPosition = position;
	this->m_hovering = false;

	// Prepare values for render calculations
	this->m_sliderBox = D2D1::RoundedRect(this->m_gridPosition.getPosition(), 5.0f * this->m_currentScale, 5.0f * this->m_currentScale);
	this->m_buttonWidth = ((this->m_sliderBox.rect.right - this->m_sliderBox.rect.left) * 0.02f);
	this->m_sliderWidth = this->m_sliderBox.rect.right - this->m_sliderBox.rect.left - (this->m_buttonWidth * 2.0f);
	this->m_sliderHeight = this->m_sliderBox.rect.bottom - this->m_sliderBox.rect.top;

	this->m_filledBox = D2D1::RoundedRect(D2D1::RectF(
		this->m_sliderBox.rect.left,
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.left + (this->m_sliderWidth * this->m_currentPercentage + this->m_buttonWidth),
		this->m_sliderBox.rect.bottom),
		5.0f * this->m_currentScale,
		5.0f * this->m_currentScale
	);

	this->m_sliderButton = std::make_unique<Button>(
		GridPosition(
			this->m_filledBox.rect.right + this->m_buttonWidth,
			this->m_filledBox.rect.right - this->m_buttonWidth,
			this->m_filledBox.rect.top,
			this->m_filledBox.rect.bottom),
		descriptiveFormat,
		L"",
		10.0f,
		2.5f * this->m_currentScale
		);
	this->m_sliderButton->changeScalable(false);

	this->m_textDistance = textDistanceToSlider;
	this->m_currentTextDistance = this->m_textDistance;
	this->m_descriptiveText = std::make_unique<Text>(GridPosition(
		this->m_sliderBox.rect.left - this->m_currentTextDistance,
		this->m_sliderBox.rect.left - 10.0f,
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.bottom),
		descriptiveFormat,
		text);

	sliderFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_LEADING);
	this->m_minText = std::make_unique<Text>(GridPosition(
		this->m_sliderBox.rect.left - 2.5f,
		this->m_sliderBox.rect.left + 15.0f,
		this->m_sliderBox.rect.bottom,
		this->m_sliderBox.rect.bottom + 25.0f),
		sliderFormat,
		std::to_wstring((UINT)m_minValue)
		);

	sliderFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_TRAILING);
	this->m_maxText = std::make_unique<Text>(GridPosition(
		this->m_sliderBox.rect.right - 25.0f,
		this->m_sliderBox.rect.right,
		this->m_sliderBox.rect.bottom,
		this->m_sliderBox.rect.bottom + 25.0f),
		sliderFormat,
		std::to_wstring((UINT)m_maxValue)
		);

	sliderFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_CENTER);
	this->m_currentText = std::make_unique<Text>(GridPosition(
		this->m_filledBox.rect.right - (this->m_sliderWidth * 0.15f),
		this->m_filledBox.rect.right + (this->m_sliderWidth * 0.15f),
		this->m_filledBox.rect.top - (this->m_sliderWidth * 0.15f),
		this->m_filledBox.rect.top - (this->m_sliderWidth * 0.05f)),
		sliderFormat,
		std::to_wstring((UINT)m_sliderValue)
		);

	this->m_sliderButton->changeButtonColor(Color(0x6b3e75, 1.0f), Color(0x6b3e75, 1.0f), Color(0x6b3e75, 1.0f));
	this->m_sliderColor.m_color = 0xffffff;
	this->m_sliderColor.m_opacity = 1.0f;

	this->m_filledColor.m_color = 0xfbb954;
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
	m_hovering = checkMouseHover();

	if (((IO::get()->mouseDown(IO::MouseButton::LEFT) || GP::getInstance()->gamePadDown(GP::A)) && checkMouseHover()) || m_mouseHolding)
	{
		updateFilledBox();
		updateButton();
		updateSliderText();
		updateCurrentValue();
		m_mouseHolding = true;
	}

	if (m_mouseHolding && (IO::get()->mouseReleased(IO::MouseButton::LEFT) || GP::getInstance()->gamePadReleased(GP::A)))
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

void Slider::ChangeText(std::wstring text)
{
	this->m_descriptiveText->changeText(text);
}

void Slider::changeCurrentValue(float value)
{
	//Set value
	m_sliderValue = value;

	//Update appearence

	this->m_currentPercentage = m_sliderValue / m_maxValue;
	if (this->m_currentPercentage < 0.0f)
	{
		this->m_currentPercentage = 0.0f;
	}
	else if (this->m_currentPercentage > 1.0f)
	{
		this->m_currentPercentage = 1.0f;
	}
	this->m_filledBox = D2D1::RoundedRect(D2D1::RectF(
		this->m_sliderBox.rect.left,
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.left + ((this->m_sliderWidth * this->m_currentPercentage) + this->m_buttonWidth),
		this->m_sliderBox.rect.bottom),
		5.0f * this->m_currentScale,
		5.0f * this->m_currentScale
	);

	updateButton();
	updateSliderText();
}

void Slider::changeSliderBoundries(float min, float max)
{
	// Define values and state of the slider
	this->m_minValue = min;
	this->m_maxValue = max;
	m_sliderValue = Clamp(m_sliderValue, min, max);
	this->m_range = this->m_maxValue - this->m_minValue;
	this->m_currentPercentage = (static_cast<float>(this->m_sliderValue) - this->m_minValue) / (this->m_range);

	this->m_filledBox = D2D1::RoundedRect(D2D1::RectF(
		this->m_sliderBox.rect.left,
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.left + (this->m_sliderWidth * this->m_currentPercentage + this->m_buttonWidth),
		this->m_sliderBox.rect.bottom),
		5.0f * this->m_currentScale,
		5.0f * this->m_currentScale
	);

	m_minText->changeText(std::to_wstring((UINT)min));
	m_maxText->changeText(std::to_wstring((UINT)max));

}

float Slider::getSliderValue() const
{
	return m_sliderValue;
}

D2D1_RECT_F Slider::getPosition() const
{
	return m_sliderBox.rect;
}

float Slider::getSliderMaxValue() const
{
	return m_maxValue;
}

float Slider::getSliderMinValue() const
{
	return m_minValue;
}

void Slider::scale()
{
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->m_currentTextDistance = this->m_textDistance * this->m_currentScale;
	this->update();
}

// For now we currently do not have scalable UI,
// This will be fixed at a later stage and will happen in this function.
void Slider::update()
{
	// Update the main part of the slider
	this->m_sliderBox = D2D1::RoundedRect(this->m_gridPosition.getPosition(), 5.0f * this->m_currentScale, 5.0f * this->m_currentScale);
	this->m_buttonWidth = ((this->m_sliderBox.rect.right - this->m_sliderBox.rect.left) * 0.02f);
	this->m_sliderWidth = this->m_sliderBox.rect.right - this->m_sliderBox.rect.left - (this->m_buttonWidth * 2.0f);
	this->m_sliderHeight = this->m_sliderBox.rect.bottom - this->m_sliderBox.rect.top;

	this->m_filledBox = D2D1::RoundedRect(D2D1::RectF(
		this->m_sliderBox.rect.left,
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.left + ((this->m_sliderWidth * this->m_currentPercentage) + this->m_buttonWidth),
		this->m_sliderBox.rect.bottom),
		5.0f * this->m_currentScale,
		5.0f * this->m_currentScale
	);

	this->m_sliderButton->changeButtonPosition(
		this->m_filledBox.rect.right - this->m_buttonWidth,
		this->m_filledBox.rect.right + this->m_buttonWidth,
		this->m_filledBox.rect.top,
		this->m_filledBox.rect.bottom,
		2.5f * this->m_currentScale
	);

	// Update all text objects
	this->updateSliderText();
	this->m_descriptiveText->changePosition(
		this->m_sliderBox.rect.left - this->m_currentTextDistance,
		this->m_sliderBox.rect.left - (10.0f * this->m_currentScale),
		this->m_sliderBox.rect.top,
		this->m_sliderBox.rect.bottom
	);
	this->m_minText->changePosition(
		this->m_sliderBox.rect.left - (2.5f * this->m_currentScale),
		this->m_sliderBox.rect.left + (15.0f * this->m_currentScale),
		this->m_sliderBox.rect.bottom,
		this->m_sliderBox.rect.bottom + (25.0f * this->m_currentScale)
	);
	this->m_maxText->changePosition(
		this->m_sliderBox.rect.right - (25.0f * this->m_currentScale),
		this->m_sliderBox.rect.right,
		this->m_sliderBox.rect.bottom,
		this->m_sliderBox.rect.bottom + (25.0f * this->m_currentScale)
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

	if (m_hovering || m_mouseHolding)
	{
		this->m_currentText->render();
	}
}
