#include "pch.h"
#include "Crosshair.h"

Crosshair::Crosshair() noexcept
{
	this->m_canReach = true;
	this->m_dotSize = 1.5f;
	this->m_maxCircleSize = 4.0f;
	this->m_currentCircleSize = this->m_maxCircleSize;
	this->m_screenCenter.x = static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f;
	this->m_screenCenter.y = static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f;

	this->m_crosshairDot = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_dotSize,
		this->m_dotSize
	);

	this->m_crosshairCircle = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_currentCircleSize,
		this->m_currentCircleSize
	);

	m_color.m_color = 0xffffff;
	m_color.m_opacity = 0.5f;
}

void Crosshair::showCanReachFeedback(bool reach)
{
	this->m_canReach = reach;
}

void Crosshair::updateFeedback(float percentage, double dt)
{
	this->m_currentCircleSize = this->m_maxCircleSize * percentage;

	this->m_crosshairCircle = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_currentCircleSize,
		this->m_currentCircleSize
	);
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
		this->m_currentCircleSize,
		this->m_currentCircleSize
	);
}

void Crosshair::render()
{
	this->updateBrush(this->m_color.m_color, this->m_color.m_opacity);
	Graphics::getInstance()->get2DRenderTarget()->FillEllipse(this->m_crosshairDot, this->m_brush.Get());
	Graphics::getInstance()->get2DRenderTarget()->DrawEllipse(this->m_crosshairCircle, this->m_brush.Get());

	if (this->m_canReach)
	{

	}
}
