#include "pch.h"
#include "Slider.h"

// Calculates the current value based on what percentage of the slider is filled
void Slider::updateCurrentValue()
{
	// Calculate the current percentage of the slider
	float sliderWidth = this->m_sliderBox.right - this->m_sliderBox.left;
	float filledWidth = this->m_filledBox.right - this->m_filledBox.left;
	float percentage = (filledWidth / sliderWidth);

	// Calculate slider range and value
	float range = m_maxValue - m_minValue;
	float currentValue = percentage * range;
	m_sliderValue = (UINT)(m_minValue + currentValue);
}

// For updating the filled rectangle when the player is holding the slider
void Slider::updateFilledBox()
{
	// calculate based on mouse positon how slider should be changed.
	// cap it if it goes beyond the slider.
	float filledBoxRight = (float)IO::get()->getMouseCoordinates().x;
	if (filledBoxRight > m_sliderBox.right) {
		filledBoxRight = m_sliderBox.right;
	}
	else if (filledBoxRight < m_sliderBox.left)
	{
		filledBoxRight = m_sliderBox.left;
	}

	// update filled now based on the mouse positon.
	this->m_filledBox = D2D1::RectF(
		m_sliderBox.left,
		m_sliderBox.top,
		filledBoxRight,
		m_sliderBox.bottom
	);
}

// For updating the text object with new values and position
void Slider::updateSliderText()
{
	this->m_currentText->changeText(std::to_wstring(m_sliderValue));

	this->m_currentText->changePosition(D2D1::RectF(
		this->m_filledBox.right - 50.0f,
		this->m_filledBox.top - 30.0f,
		this->m_filledBox.right + 50.0f,
		this->m_filledBox.top - 10.0f)
	);
}

// For updating the position of the button
void Slider::updateButton()
{
	this->m_sliderButton = D2D1::Ellipse(
		D2D1::Point2F(
			m_filledBox.right,
			m_filledBox.bottom + ((m_filledBox.top - m_filledBox.bottom) / 2.0f)
		),
		10.f,
		10.f
	);
}

Slider::Slider(D2D1_RECT_F sliderPosition, IDWriteTextFormat* descriptiveFormat, IDWriteTextFormat* sliderFormat, std::wstring text, float minValue, float maxValue, float textDistanceToSlider) noexcept
{
	this->m_mouseHolding = false;
	this->m_minValue = minValue;
	this->m_maxValue = maxValue;
	this->m_sliderValue = (UINT)(maxValue*0.5);
	this->m_sliderBox = sliderPosition;
	this->m_filledBox = D2D1::RectF(
		this->m_sliderBox.left,
		this->m_sliderBox.top,
		this->m_sliderBox.right - ((this->m_sliderBox.right - this->m_sliderBox.left) / 2.0f),
		this->m_sliderBox.bottom
	);

	this->m_sliderButton = D2D1::Ellipse(
		D2D1::Point2F(
			m_filledBox.right,
			m_filledBox.bottom + ((m_filledBox.top - m_filledBox.bottom) / 2.0f)
		),
		10.f,
		10.f
	);

	this->m_textdistanceToslider = textDistanceToSlider;
	this->m_descriptiveText = std::unique_ptr<Text>(new Text(D2D1::RectF(
		this->m_sliderBox.left - this->m_textdistanceToslider,
		this->m_sliderBox.top,
		this->m_sliderBox.left - 10.0f,
		this->m_sliderBox.bottom),
		descriptiveFormat,
		text)
		);

	this->m_minText = std::unique_ptr<Text>(new Text(D2D1::RectF(
		this->m_sliderBox.left - 50.0f,
		this->m_sliderBox.bottom,
		this->m_sliderBox.left + 50.0f,
		this->m_sliderBox.bottom + 20.0f),
		sliderFormat,
		std::to_wstring((UINT)m_minValue))
		);

	this->m_maxText = std::unique_ptr<Text>(new Text(D2D1::RectF(
		this->m_sliderBox.right - 50.0f,
		this->m_sliderBox.bottom,
		this->m_sliderBox.right + 50.0f,
		this->m_sliderBox.bottom + 20.0f),
		sliderFormat,
		std::to_wstring((UINT)m_maxValue))
		);

	this->m_currentText = std::unique_ptr<Text>(new Text(D2D1::RectF(
		this->m_filledBox.right - 50.0f,
		this->m_filledBox.top - 20.0f,
		this->m_filledBox.right + 50.0f,
		this->m_filledBox.top - 5.0f),
		sliderFormat,
		std::to_wstring(m_sliderValue))
		);

	this->m_sliderColor = 0xffffff;
	this->m_sliderOpacity = 1.0f;

	this->m_filledColor = 0x71c535;
	this->m_filledOpacity = 0.5;

	this->m_buttonColor = 0xc58935;
	this->m_buttonOpacity = 1.0f;
}

bool Slider::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_sliderBox.left
		&& IO::get()->getMouseCoordinates().x < m_sliderBox.right
		&& IO::get()->getMouseCoordinates().y > m_sliderBox.top
		&& IO::get()->getMouseCoordinates().y < m_sliderBox.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

// If return true then player is done with slider,
// otherwise returns false.
bool Slider::checkMouseHold()
{
	if ((IO::get()->mouseDown(IO::MouseButton::LEFT) && checkMouseHover()) || m_mouseHolding)
	{
		updateFilledBox();
		updateCurrentValue();
		updateButton();
		updateSliderText();

		if (!m_mouseHolding)
		{
			m_mouseHolding = true;
		}
	}

	if (m_mouseHolding && IO::get()->mouseReleased(IO::MouseButton::LEFT))
	{
		// Player has decided what slider value they want
		m_mouseHolding = false;
		return true;
	}
	else
	{
		// Player is still deciding or not interacting with the slider
		return false;
	}
}

void Slider::changeBaseColor(UINT32 sliderHexColor, float sliderOpacity, UINT32 textHexColor, float textOpacity)
{
	this->m_sliderColor = sliderHexColor;
	this->m_sliderOpacity = sliderOpacity;
	this->m_descriptiveText->changeColor(textHexColor, textOpacity);
	this->m_minText->changeColor(textHexColor, textOpacity);
	this->m_maxText->changeColor(textHexColor, textOpacity);
	this->m_currentText->changeColor(textHexColor, textOpacity);
}

void Slider::changeFilledColor(UINT32 ButtonHexColor, float ButtonOpacity)
{
	this->m_filledColor = ButtonHexColor;
	this->m_filledOpacity = ButtonOpacity;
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
	return m_sliderBox;
}

// For now we currently do not have scalable UI,
// This will be fixed at a later stage and will happen in this function.
void Slider::update()
{

}

// To ensure everything get's rendered in the correct order, the calls have to be structed in this way.
// 1. Filled box 2. Slider outline 3. Button 4. Text.
void Slider::render() 
{
	this->updateBrush(m_filledColor, m_filledOpacity);
	Graphics::getInstance()->get2DRenderTarget()->FillRectangle(m_filledBox, m_brush.Get());

	this->updateBrush(m_sliderColor, m_sliderOpacity);
	Graphics::getInstance()->get2DRenderTarget()->DrawRectangle(m_sliderBox, m_brush.Get());

	this->updateBrush(m_buttonColor, m_buttonOpacity);
	Graphics::getInstance()->get2DRenderTarget()->FillEllipse(m_sliderButton, m_brush.Get());

	this->m_descriptiveText->render();
	this->m_minText->render();
	this->m_maxText->render();

	if (checkMouseHover() || m_mouseHolding) 
	{
		this->m_currentText->render();
	}
}
