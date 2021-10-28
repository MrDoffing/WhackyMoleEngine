#include "pch.h"
#include "Arrow.h"

Arrow::Arrow() noexcept
{
	// For now the center position is in the middle of the screen
	this->m_centerPosition = D2D1::Point2F(
		(static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f), 
		(static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f)
	);
    this->m_rotation = 0.0f;

	this->m_originalSize = 5.0f;
	this->m_currentSize = this->m_originalSize;

    this->m_left = D2D1::Rect(
        this->m_centerPosition.x - this->m_currentSize * 4.0f, 
        this->m_centerPosition.y - this->m_currentSize, 
        this->m_centerPosition.x, 
        this->m_centerPosition.y
    );

    this->m_right = D2D1::Rect(
        this->m_centerPosition.x - this->m_currentSize,
        this->m_centerPosition.y - this->m_currentSize * 4.0f,
        this->m_centerPosition.x,
        this->m_centerPosition.y
    );

	this->m_color.m_color = 0xfbb954;
	this->m_color.m_opacity = 0.5f;
}

void Arrow::setOpacity(float alpha)
{
	this->m_color.m_opacity = alpha;
}

// Set the center position of the arrow in pixels
void Arrow::setPosition(float x, float y)
{
    this->m_centerPosition.x = x;
    this->m_centerPosition.y = y;
    this->update();
}

void Arrow::setRotation(float rotation)
{
    this->m_rotation = rotation;
}

void Arrow::setScale(float percentage)
{
    this->m_currentSize = this->m_originalSize * percentage;
    this->update();
}

void Arrow::scale()
{
    // For now we do not scale the arrow when we want to scale the UI
}

void Arrow::update()
{
    this->m_left = D2D1::Rect(
        this->m_centerPosition.x - this->m_currentSize * 4.0f,
        this->m_centerPosition.y - this->m_currentSize,
        this->m_centerPosition.x,
        this->m_centerPosition.y
    );

    this->m_right = D2D1::Rect(
        this->m_centerPosition.x - this->m_currentSize,
        this->m_centerPosition.y - this->m_currentSize * 4.0f,
        this->m_centerPosition.x,
        this->m_centerPosition.y
    );
}

void Arrow::render()
{
    // Apply the current set rotation
    Graphics::getInstance()->get2DRenderTarget()->SetTransform(D2D1::Matrix3x2F::Rotation(this->m_rotation, this->m_centerPosition));

    // Draw the arrow
    this->updateBrush(this->m_color.m_color, this->m_color.m_opacity);
    Graphics::getInstance()->get2DRenderTarget()->FillRectangle(this->m_left, this->m_brush.Get());
    Graphics::getInstance()->get2DRenderTarget()->FillRectangle(this->m_right, this->m_brush.Get());

    // Reset the rotation of the rendertarget for other widgets
    Graphics::getInstance()->get2DRenderTarget()->SetTransform(D2D1::Matrix3x2F::Rotation(0.0f, this->m_centerPosition));
}
