#include "pch.h"
#include "Crosshair.h"

Crosshair::Crosshair() noexcept
{
	this->m_dotSize = 1.5f;
	this->m_circleSize = 4.0f;
	this->m_screenCenter.x = static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f;
	this->m_screenCenter.y = static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f;

	this->m_crosshairDot = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_dotSize,
		this->m_dotSize
	);

	this->m_crosshairCircle = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_circleSize,
		this->m_circleSize
	);

	m_color.m_color = 0xffffff;
	m_color.m_opacity = 0.5f;
}

void Crosshair::scale()
{
	// We don't want the crosshair to scale so this function doesn't do anything
}

void Crosshair::update()
{
	this->m_screenCenter.x = static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f;
	this->m_screenCenter.y = static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f;


	this->m_crosshairDot = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_dotSize,
		this->m_dotSize
	);

	this->m_crosshairCircle = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_circleSize,
		this->m_circleSize
	);
}

void Crosshair::render()
{
	this->updateBrush(m_color.m_color, m_color.m_opacity);
	Graphics::getInstance()->get2DRenderTarget()->FillEllipse(this->m_crosshairDot, this->m_brush.Get());
	Graphics::getInstance()->get2DRenderTarget()->DrawEllipse(this->m_crosshairCircle, this->m_brush.Get());
}
