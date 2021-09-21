#include "pch.h"
#include "Checkbox.h"

// For checking if the mouse is on the checkbox or not.
bool Checkbox::checkMousePosition()
{
	return m_mouseX > m_interactBox.left
		&& m_mouseX < m_interactBox.right
		&& m_mouseY > m_interactBox.top
		&& m_mouseY < m_interactBox.bottom;
}

// The onEvent function will manage all possible interactions with the button.
// If the button gets interacted with it then sends out the event it has stored.
// This will be implimented later.
void Checkbox::onEvent(const Event* e)
{
	EventID id = e->getID();
}

Checkbox::Checkbox(D2D1_RECT_F boxPosition, std::wstring text, UINT32 checkHexColor, float checkOpacity, float textPadding) noexcept
{
	this->m_checked = false;
	this->m_checkBoxColor = checkHexColor;
	this-> m_checkBoxOpacity = checkOpacity;

	this->m_filledBoxColor = 0xffffff;
	this->m_filledBoxOpacity = 0.25f;

	this->m_textPadding = textPadding;
	this->m_interactBox = boxPosition;

	this->m_text->changeText(text);
	this->m_text->changePosition(D2D1::RectF(
		boxPosition.left - 100.0f,
		boxPosition.top,
		boxPosition.left - textPadding,
		boxPosition.bottom
	)
	);
}

// For now we currently do not have scalable UI,
// This will be fixed at a later stage and will happen in this function.
void Checkbox::update()
{

}

void Checkbox::render()
{
	if (m_checked) {
		// Fill block and then draw outline
		this->updateBrush(m_filledBoxColor, m_filledBoxOpacity);
		Graphics::getInstance()->get2DRenderTarget()->FillRectangle(m_interactBox, m_brush.Get());
	}
	else {
	}
	// If not checked then only draw outline
	this->updateBrush(m_checkBoxColor, m_checkBoxOpacity);
	Graphics::getInstance()->get2DRenderTarget()->DrawRectangle(m_interactBox, m_brush.Get());
	this->m_text->render();
}
