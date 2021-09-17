#include "pch.h"
#include "Slider.h"

void Slider::updateFilled()
{
}

bool Slider::checkMousePosition()
{
	return m_mouseX > m_interactBox.left
		&& m_mouseX < m_interactBox.right
		&& m_mouseY > m_interactBox.top
		&& m_mouseY < m_interactBox.bottom;
}

void Slider::onEvent(const Event* e)
{

}

Slider::Slider(D2D1_RECT_F sliderPosition, std::wstring text, UINT32 hexColor, float opacity, float textPadding) noexcept
{

}

void Slider::update()
{
}

void Slider::render()
{
	//Render filled amount
	this->updateBrush(m_boxHoverColor, m_boxHoverOpacity);
	m_renderTarget->FillRectangle(m_interactBox, m_brush.Get());
	//Render outline of slider
	this->updateBrush(m_boxHoverColor, m_boxHoverOpacity);
	m_renderTarget->DrawRectangle();
	//Render interactive circle
	this->updateBrush(m_boxHoverColor, m_boxHoverOpacity);
	m_renderTarget->FillEllipse();

	this->m_descriptiveText->render();
	this->m_minText->render();
	this->m_maxText->render();

	if (checkMousePosition()) {
		this->m_currentText->render();
	}
}
