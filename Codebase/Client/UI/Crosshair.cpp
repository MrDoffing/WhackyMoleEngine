#include "pch.h"
#include "Crosshair.h"

void Crosshair::renderLines()
{
	// The horizontal lines
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding,
			this->m_screenCenter.y + this->m_maxCircleSize + this->m_linePadding),
		m_brush.Get(),
		this->m_lineSize
	);

	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_linePadding,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_linePadding,
			this->m_screenCenter.y + this->m_maxCircleSize + this->m_linePadding),
		m_brush.Get(),
		this->m_lineSize
	);

	// The vertical lines on the left side
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding + this->m_lineLength,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		m_brush.Get(),
		this->m_lineSize
	);

	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding,
			this->m_screenCenter.y + this->m_maxCircleSize + this->m_linePadding),
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding + this->m_lineLength,
			this->m_screenCenter.y + this->m_maxCircleSize + this->m_linePadding),
		m_brush.Get(),
		this->m_lineSize
	);

	// The vertical lines on the right side
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_linePadding,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_linePadding - this->m_lineLength,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		m_brush.Get(),
		this->m_lineSize
	);

	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_linePadding,
			this->m_screenCenter.y + this->m_maxCircleSize + this->m_linePadding),
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_linePadding - this->m_lineLength,
			this->m_screenCenter.y + this->m_maxCircleSize + this->m_linePadding),
		m_brush.Get(),
		this->m_lineSize
	);
}

Crosshair::Crosshair() noexcept
{
	this->m_canReach = true;

	this->m_dotSize = 1.5f;
	this->m_maxCircleSize = 8.0f;
	this->m_hitmarkerAnimation = float2(20.0f, 25.0f);

	this->m_lineSize = 1.0f;
	this->m_lineLength = this->m_maxCircleSize * 0.5f;
	this->m_linePadding = this->m_maxCircleSize * 0.5f;

	this->m_currentCircleSize = this->m_maxCircleSize;
	this->m_screenCenter.x = static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f;
	this->m_screenCenter.y = static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f;

	this->m_crosshairDot = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_dotSize,
		this->m_dotSize
	);

	this->m_crosshairCooldownCircle = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_currentCircleSize,
		this->m_currentCircleSize
	);

	this->m_crosshairCircle = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_maxCircleSize,
		this->m_maxCircleSize
	);

	this->m_circleColor.m_color = 0xffffff;
	this->m_circleColor.m_opacity = 0.4f;

	this->m_lineColor.m_color = 0xffffff;
	this->m_lineColor.m_opacity = 0.8f;
}

void Crosshair::showCanReachFeedback(bool reach)
{
	this->m_canReach = reach;
}

void Crosshair::updateFeedback(float percentage)
{
	this->m_currentCircleSize = this->m_maxCircleSize * (1.0f - percentage);

	this->m_crosshairCooldownCircle = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_currentCircleSize,
		this->m_currentCircleSize
	);

	if (percentage > 0.0f)
	{
		this->m_lineColor.m_opacity = 0.4f;
	}
	else
	{
		this->m_lineColor.m_opacity = 0.8f;
	}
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

	this->m_crosshairCooldownCircle = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_currentCircleSize,
		this->m_currentCircleSize
	);

	this->m_crosshairCircle = D2D1::Ellipse(
		this->m_screenCenter,
		this->m_maxCircleSize,
		this->m_maxCircleSize
	);
}

void Crosshair::draw()
{
	this->setBrush(this->m_circleColor.m_color, this->m_circleColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillEllipse(this->m_crosshairDot, this->m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->DrawEllipse(this->m_crosshairCooldownCircle, this->m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->DrawEllipse(this->m_crosshairCircle, this->m_brush.Get());

	if (this->m_canReach)
	{
		this->setBrush(this->m_lineColor.m_color, this->m_lineColor.m_opacity);
		this->renderLines();
		this->renderHitmarker();
	}
}

void Crosshair::renderHitmarker()
{
	this->m_hitmarker = this->m_hitmarkerAnimation.x;

	// Top Right
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_hitmarker,
			this->m_screenCenter.y - this->m_maxCircleSize),
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_hitmarker),
		m_brush.Get(),
		this->m_lineSize
	);

	// Top Left
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_hitmarker,
			this->m_screenCenter.y - this->m_maxCircleSize),
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_hitmarker),
		m_brush.Get(),
		this->m_lineSize
	);

	// Bottom left
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_hitmarker,
			this->m_screenCenter.y + this->m_maxCircleSize),
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize,
			this->m_screenCenter.y + this->m_maxCircleSize + this->m_hitmarker),
		m_brush.Get(),
		this->m_lineSize
	);

	// Bottom Right
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_hitmarker,
			this->m_screenCenter.y + this->m_maxCircleSize),
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize,
			this->m_screenCenter.y + this->m_maxCircleSize + this->m_hitmarker),
		m_brush.Get(),
		this->m_lineSize
	);
}
