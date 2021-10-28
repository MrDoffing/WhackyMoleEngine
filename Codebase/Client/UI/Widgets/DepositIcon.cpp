#include "pch.h"
#include "DepositIcon.h"

DepositIcon::DepositIcon() noexcept
{
	this->m_centerPosition = D2D1::Point2F(
		(static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f),
		(static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f)
	);

	this->m_rotation = 0.0f;

	this->m_originalSize = 10.0f;
	this->m_currentSize = this->m_originalSize;

	this->m_icon = D2D1::Rect(
		this->m_centerPosition.x - this->m_currentSize,
		this->m_centerPosition.y - this->m_currentSize,
		this->m_centerPosition.x + this->m_currentSize,
		this->m_centerPosition.y + this->m_currentSize
	);

	this->m_color.m_color = 0xfb6b1d;
	this->m_color.m_opacity = 0.5f;
}

void DepositIcon::setOpacity(float alpha)
{
	this->m_color.m_opacity = alpha;
}

void DepositIcon::setPosition(float x, float y)
{
	this->m_centerPosition.x = x;
	this->m_centerPosition.y = y;
	this->update();
}

void DepositIcon::setRotation(float rotation)
{
	this->m_rotation = rotation;
}

void DepositIcon::setScale(float percentage)
{
	this->m_currentSize = this->m_originalSize * percentage;
	this->update();
}

void DepositIcon::scale()
{
	// For now we do not scale the icon when we want to scale the UI
}

void DepositIcon::update()
{
	this->m_icon = D2D1::Rect(
		this->m_centerPosition.x - this->m_currentSize,
		this->m_centerPosition.y - this->m_currentSize,
		this->m_centerPosition.x + this->m_currentSize,
		this->m_centerPosition.y + this->m_currentSize
	);
}

void DepositIcon::render()
{
	// Apply the current set rotation
	Graphics::getInstance()->get2DRenderTarget()->SetTransform(D2D1::Matrix3x2F::Rotation(this->m_rotation, this->m_centerPosition));

	// Draw the icon
	this->updateBrush(this->m_color.m_color, this->m_color.m_opacity);
	Graphics::getInstance()->get2DRenderTarget()->FillRectangle(this->m_icon, this->m_brush.Get());

	// Reset the rotation of the rendertarget for other widgets
	Graphics::getInstance()->get2DRenderTarget()->SetTransform(D2D1::Matrix3x2F::Rotation(0.0f, this->m_centerPosition));
}
