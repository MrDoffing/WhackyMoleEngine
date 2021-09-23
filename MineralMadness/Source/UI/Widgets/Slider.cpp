#include "pch.h"
#include "Slider.h"

float Slider::calculateCurrentValue()
{
	return 0.0f;
}

bool Slider::checkMouseOnButton()
{
	return IO::get()->getMouseCoordinates().x > m_sliderButton.point.x - m_sliderButton.radiusX
		&& IO::get()->getMouseCoordinates().x < m_sliderButton.point.x + m_sliderButton.radiusX
		&& IO::get()->getMouseCoordinates().y > m_sliderButton.point.y + m_sliderButton.radiusY
		&& IO::get()->getMouseCoordinates().y < m_sliderButton.point.y - m_sliderButton.radiusY;
}

// For updating the filled rectangle when the player is holding the slider
void Slider::updateFilled()
{
	this->m_filledBox = D2D1::RectF(
		m_sliderBox.left,
		m_sliderBox.top,
		(float)IO::get()->getMouseCoordinates().x,
		m_sliderBox.bottom
	);
}

Slider::Slider() noexcept
{

}

Slider::Slider(D2D1_RECT_F sliderPosition, IDWriteTextFormat* descriptiveFormat, IDWriteTextFormat* sliderFormat, std::wstring text, float textDistanceToSlider) noexcept
{
	this->m_sliderBox = sliderPosition;
	this->m_sliderColor = 0xffffff;
	this->m_sliderOpacity = 1.0f;

	this->m_filledBox = D2D1::RectF(
		sliderPosition.left,
		sliderPosition.top,
		sliderPosition.right - ((sliderPosition.right - sliderPosition.left) / 2.0f),
		sliderPosition.bottom
	);
	this->m_filledColor = 0x71c535;
	this->m_filledOpacity = 0.5;

	this->m_sliderButton = D2D1::Ellipse(
		D2D1::Point2F(
			m_filledBox.right,
			m_filledBox.bottom + ((m_filledBox.top - m_filledBox.bottom) / 2.0f)
		),
		10.f,
		10.f
	);
	this->m_buttonColor = 0xc58935;
	this->m_buttonOpacity = 1.0f;
}

bool Slider::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_sliderBox.left
		&& IO::get()->getMouseCoordinates().x < m_sliderBox.right
		&& IO::get()->getMouseCoordinates().y > m_sliderBox.top
		&& IO::get()->getMouseCoordinates().y < m_sliderBox.bottom;
}

bool Slider::checkMouseHold()
{
	if (IO::get()->mouseDown(IO::MouseButton::LEFT) && checkMouseOnButton())
	{
		updateFilled();
	}

	return false;
}

void Slider::changeBaseColor(UINT32 sliderHexColor, float sliderOpacity, UINT32 textHexColor, float textOpacity)
{

}

void Slider::changeFilledColor(UINT32 ButtonHexColor, float ButtonOpacity)
{

}

void Slider::changeDescriptiveTextFormat(IDWriteTextFormat* format)
{

}

void Slider::changeSliderTextFormat(IDWriteTextFormat* format)
{

}

void Slider::ChangeText(std::wstring text)
{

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

	this->m_descriptiveText.render();
	this->m_minText.render();
	this->m_maxText.render();

	if (checkMouseHover()) {
		this->m_currentText.render();
	}
}
