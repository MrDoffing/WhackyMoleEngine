#include "pch.h"
#include "Checkbox.h"

Checkbox::Checkbox()
{
	this->m_checkBoxPosition = D2D1::RectF(600.0f, 600.0f, 625.0f, 625.0f);
	this->m_text.changeText(L"Text Holder");
	this->m_textDistanceToCheckBox = 200.0f;

	this->m_text.changePosition(D2D1::RectF(
		m_checkBoxPosition.left - m_textDistanceToCheckBox,
		m_checkBoxPosition.top,
		m_checkBoxPosition.left - 10.0f,
		m_checkBoxPosition.bottom
	)
	);

	this->m_checked = false;
	this->m_checkBoxColor = 0xffffff;
	this->m_checkBoxOpacity = 1.0f;

	this->m_filledBoxColor = 0xcc0000;
	this->m_filledBoxOpacity = 1.0f;
}

Checkbox::Checkbox(D2D1_RECT_F checkBoxPosition, IDWriteTextFormat* format, std::wstring text, float textDistanceTocheckBox) noexcept
{
	this->m_checkBoxPosition = checkBoxPosition;
	this->m_text.changeText(text);
	this->m_text.changeFormat(format);
	this->m_textDistanceToCheckBox = textDistanceTocheckBox;

	this->m_text.changePosition(D2D1::RectF(
		m_checkBoxPosition.left - m_textDistanceToCheckBox,
		m_checkBoxPosition.top,
		m_checkBoxPosition.left - 10.0f,
		m_checkBoxPosition.bottom
	)
	);

	this->m_checked = false;
	this->m_checkBoxColor = 0xffffff;
	this->m_checkBoxOpacity = 1.0f;

	this->m_filledBoxColor = 0xcc0000;
	this->m_filledBoxOpacity = 1.0f;
}

bool Checkbox::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_checkBoxPosition.left
		&& IO::get()->getMouseCoordinates().x < m_checkBoxPosition.right
		&& IO::get()->getMouseCoordinates().y > m_checkBoxPosition.top
		&& IO::get()->getMouseCoordinates().y < m_checkBoxPosition.bottom;
}

bool Checkbox::checkMouseClick()
{
	// The checkBox was clicked
	if (IO::get()->mousePressed(IO::MouseButton::LEFT) && checkMouseHover()) {
		// The check box was filled in, time to uncheck
		if (m_checked) 
		{
			// What happenes when we want to uncheck something?
			//
			//
		}
		// The checkbox was not filled in, time to check it
		else {
			// What happens when we have checked it?
			//
			//
		}
		// Either way no matter it current state, we need to toggle it to the opposite one
		m_checked = !m_checked;
		return true;
	}
	// We failed clicking on the checkbox
	return false;
}

void Checkbox::changeBaseColor(UINT32 checkBoxHexColor, float checkBoxOpacity, UINT32 textHexColor, float textOpacity)
{
	this->m_checkBoxColor = checkBoxHexColor;
	this->m_checkBoxOpacity = checkBoxOpacity;
	this->m_text.changeColor(textHexColor, textOpacity);
}

void Checkbox::changeFilledColor(UINT32 checkBoxHexColor, float checkBoxOpacity)
{
	this->m_checkBoxColor = checkBoxHexColor;
	this->m_checkBoxOpacity = checkBoxOpacity;
}

D2D1_RECT_F Checkbox::getPosition() const
{
	return m_checkBoxPosition;
}

// For now we currently do not have scalable UI,
// This will be fixed at a later stage and will happen in this function.
void Checkbox::update()
{

}

void Checkbox::render()
{
	checkMouseClick();

	if (m_checked)
	{
		// If checked then fill block and draw outline
		this->updateBrush(m_filledBoxColor, m_filledBoxOpacity);
		Graphics::getInstance()->get2DRenderTarget()->FillRectangle(m_checkBoxPosition, m_brush.Get());
	}
	// If not checked then only draw outline
	this->updateBrush(m_checkBoxColor, m_checkBoxOpacity);
	Graphics::getInstance()->get2DRenderTarget()->DrawRectangle(m_checkBoxPosition, m_brush.Get());
	this->m_text.render();
}
