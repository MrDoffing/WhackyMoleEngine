#include "pch.h"
#include "Slider.h"

UINT Slider::calculateCurrentValue()
{
	float sliderWidth = this->m_sliderBox.right - this->m_sliderBox.left;
	float filledWidth = this->m_filledBox.right - this->m_filledBox.left;
	return(UINT)((filledWidth / sliderWidth) * 100.0f);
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

	this->m_currentText.changeText(std::to_wstring(calculateCurrentValue()));
	this->m_currentText.changePosition(D2D1::RectF(
		this->m_filledBox.right - 50.0f,
		this->m_filledBox.top - 30.0f,
		this->m_filledBox.right + 50.0f,
		this->m_filledBox.top - 10.0f
	)
	);
}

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

Slider::Slider() noexcept
{
	this->m_sliderBox = D2D1::RectF(800.0f, 200.0f, 900.0f, 225.0f);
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

	this->m_textdistanceToslider = 200.0f;
	this->m_descriptiveText.changeText(L"Text Holder");
	this->m_descriptiveText.changePosition(D2D1::RectF(
		this->m_sliderBox.left - this->m_textdistanceToslider,
		this->m_sliderBox.top,
		this->m_sliderBox.left - 10.0f,
		this->m_sliderBox.bottom
	)
	);

	this->m_minText.changeText(L"0");
	this->m_minText.changePosition(D2D1::RectF(
		this->m_sliderBox.left - 50.0f,
		this->m_sliderBox.bottom,
		this->m_sliderBox.left + 50.0f,
		this->m_sliderBox.bottom + 20.0f
	)
	);
	this->m_maxText.changeText(L"100");
	this->m_maxText.changePosition(D2D1::RectF(
		this->m_sliderBox.right - 50.0f,
		this->m_sliderBox.bottom,
		this->m_sliderBox.right + 50.0f,
		this->m_sliderBox.bottom + 20.0f
	)
	);
	this->m_currentText.changeText(L"50");
	this->m_currentText.changePosition(D2D1::RectF(
		this->m_filledBox.right - 50.0f,
		this->m_filledBox.top - 30.0f,
		this->m_filledBox.right + 50.0f,
		this->m_filledBox.top - 10.0f
	)
	);

	this->m_sliderColor = 0xffffff;
	this->m_sliderOpacity = 1.0f;

	this->m_filledColor = 0x71c535;
	this->m_filledOpacity = 0.5;

	this->m_buttonColor = 0xc58935;
	this->m_buttonOpacity = 1.0f;
}

Slider::Slider(D2D1_RECT_F sliderPosition, IDWriteTextFormat* descriptiveFormat, IDWriteTextFormat* sliderFormat, std::wstring text, float textDistanceToSlider) noexcept
{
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
	this->m_descriptiveText.changeText(text);
	this->m_descriptiveText.changeFormat(descriptiveFormat);
	this->m_descriptiveText.changePosition(D2D1::RectF(
		this->m_sliderBox.left - this->m_textdistanceToslider,
		this->m_sliderBox.top,
		this->m_sliderBox.left - 10.0f,
		this->m_sliderBox.bottom
	)
	);

	this->m_minText.changeText(L"0");
	this->m_minText.changeFormat(sliderFormat);
	this->m_minText.changePosition(D2D1::RectF(
		this->m_sliderBox.left - 50.0f,
		this->m_sliderBox.bottom,
		this->m_sliderBox.left + 50.0f,
		this->m_sliderBox.bottom + 20.0f
	)
	);
	this->m_maxText.changeText(L"100");
	this->m_maxText.changeFormat(sliderFormat);
	this->m_maxText.changePosition(D2D1::RectF(
		this->m_sliderBox.right - 50.0f,
		this->m_sliderBox.bottom,
		this->m_sliderBox.right + 50.0f,
		this->m_sliderBox.bottom + 20.0f
	)
	);
	this->m_maxText.changeText(L"100");
	this->m_currentText.changeFormat(sliderFormat);
	this->m_currentText.changePosition(D2D1::RectF(
		this->m_filledBox.right - 50.0f,
		this->m_filledBox.top - 30.0f,
		this->m_filledBox.right + 50.0f,
		this->m_filledBox.top - 10.0f
	)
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
		&& IO::get()->getMouseCoordinates().y < m_sliderBox.bottom;
}

bool Slider::checkMouseHold()
{
	if (IO::get()->mouseDown(IO::MouseButton::LEFT) && checkMouseHover())
	{
		updateFilled();
		updateButton();
		return true;
	}
	return false;
}

void Slider::changeBaseColor(UINT32 sliderHexColor, float sliderOpacity, UINT32 textHexColor, float textOpacity)
{
	this->m_sliderColor = sliderHexColor;
	this->m_sliderOpacity = sliderOpacity;
	this->m_descriptiveText.changeColor(textHexColor, textOpacity);
	this->m_minText.changeColor(textHexColor, textOpacity);
	this->m_maxText.changeColor(textHexColor, textOpacity);
	this->m_currentText.changeColor(textHexColor, textOpacity);
}

void Slider::changeFilledColor(UINT32 ButtonHexColor, float ButtonOpacity)
{
	this->m_filledColor = ButtonHexColor;
	this->m_filledOpacity = ButtonOpacity;
}

void Slider::changeDescriptiveTextFormat(IDWriteTextFormat* format)
{
	this->m_descriptiveText.changeFormat(format);
}

void Slider::changeSliderTextFormat(IDWriteTextFormat* format)
{
	this->m_minText.changeFormat(format);
	this->m_maxText.changeFormat(format);
	this->m_currentText.changeFormat(format);
}

void Slider::ChangeText(std::wstring text)
{
	this->m_descriptiveText.changeText(text);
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
	checkMouseHold();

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
