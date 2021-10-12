#include "pch.h"
#include "Crosshair.h"

Crosshair::Crosshair() noexcept
{
	this->m_size = 5.0f;
	this->m_screenCenter.x = static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f;
	this->m_screenCenter.y = static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f;

	//this->m_gridPosition = GridPosition(
	//	this->m_screenCenter.x,
	//	this->m_screenCenter.x,
	//	this->m_screenCenter.y,
	//	this->m_screenCenter.y);

	this->m_crosshair = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_size,
		this->m_size
	);
}

void Crosshair::scale()
{

}

void Crosshair::update()
{

}

void Crosshair::render()
{
	Graphics::getInstance()->get2DRenderTarget()->FillEllipse(this->m_crosshair, this->m_brush.Get());
}
