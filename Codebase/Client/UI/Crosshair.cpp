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

void Crosshair::renderGrappleCharges()
{
	float radius = 4.f;
	float basePadding = 30.f;
	float stepPadding = 15.f;

	float charge = m_charge;
	for (int i = 0; i < m_maxCharges; i++)
	{
		float circleRadius_inner = radius;
		float circleRadius_outer = radius;

		Color col;
		col.m_color = 0xffffff;
		col.m_opacity = 0.4f;
		this->setBrush(col.m_color, col.m_opacity);

		// circle lines
		Graphics::getInstance()->get2DdeviceContext()->DrawEllipse(
			D2D1::Ellipse(
				D2D1::Point2F(m_screenCenter.x + (basePadding + stepPadding * i), m_screenCenter.y),
				circleRadius_outer,
				circleRadius_outer
			),
			this->m_brush.Get());
		Graphics::getInstance()->get2DdeviceContext()->DrawEllipse(
			D2D1::Ellipse(
				D2D1::Point2F(m_screenCenter.x - (basePadding + stepPadding * i), m_screenCenter.y),
				circleRadius_outer,
				circleRadius_outer
			),
			this->m_brush.Get());

		// filled circles
		bool drawFilledCircle = false;
		if (i < m_remainingCharges) // if last dot
		{
			drawFilledCircle = true;
			Color col;
			col.m_color = 0xffffff;
			col.m_opacity = 0.7f;
			this->setBrush(col.m_color, col.m_opacity);
		}
		else if (i < m_remainingCharges + 1 && charge != 0)
		{
			drawFilledCircle = true;
			circleRadius_inner = radius * charge;
		}
		if (drawFilledCircle)
		{
			Graphics::getInstance()->get2DdeviceContext()->FillEllipse(
				D2D1::Ellipse(
					D2D1::Point2F(m_screenCenter.x + (basePadding + stepPadding * i), m_screenCenter.y),
					circleRadius_inner,
					circleRadius_inner
				),
				this->m_brush.Get());

			Graphics::getInstance()->get2DdeviceContext()->FillEllipse(
				D2D1::Ellipse(
					D2D1::Point2F(m_screenCenter.x - (basePadding + stepPadding * i), m_screenCenter.y),
					circleRadius_inner,
					circleRadius_inner
				),
				this->m_brush.Get());
		}
	}
}

Crosshair::Crosshair() noexcept
{
	this->m_canReach = true;

	this->m_dotSize = 1.5f;
	this->m_maxCircleSize = 15.0f;
	this->m_hitmarkerAnimation = float2(20.0f, 25.0f);
	this->m_hitmarkerMaxLineSize = 5.0f;
	this->m_hitmarkerSize = 0.0f;

	this->m_lineSize = 0.5f;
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

void Crosshair::updateHitmarker(double dt)
{
	if (this->m_hitmarkerSize > 0)
	{
		this->m_hitmarkerSize -= 25.0f * (float)dt;
	}
	else
	{
		this->m_hitmarkerSize = 0.0f;
	}
}

void Crosshair::resetHitmarker()
{
	this->m_hitmarkerSize = this->m_hitmarkerMaxLineSize;
}

void Crosshair::showCanReachFeedback(bool reach)
{
	this->m_canReach = reach;
}

void Crosshair::updateFeedback(float percentage)
{
	m_charge = (1.f - percentage);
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

void Crosshair::setGrappleCharges(int charges)
{
	m_remainingCharges = charges;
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

	renderGrappleCharges();

	if (this->m_canReach)
	{
		this->setBrush(this->m_lineColor.m_color, this->m_lineColor.m_opacity);
		this->renderLines();
		this->renderHitmarker();
	}
}

void Crosshair::renderHitmarker()
{
	float distance = 30;
	float length = 10;

	// Top
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x,
			this->m_screenCenter.y - distance),
		D2D1::Point2F(
			this->m_screenCenter.x,
			this->m_screenCenter.y - distance - length),
		m_brush.Get(),
		this->m_hitmarkerSize
	);

	// Left
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x - distance,
			this->m_screenCenter.y),
		D2D1::Point2F(
			this->m_screenCenter.x - distance - length,
			this->m_screenCenter.y),
		m_brush.Get(),
		this->m_hitmarkerSize
	);

	// Right
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x + distance,
			this->m_screenCenter.y),
		D2D1::Point2F(
			this->m_screenCenter.x + distance + length,
			this->m_screenCenter.y),
		m_brush.Get(),
		this->m_hitmarkerSize
	);

	// Bottom
	Graphics::getInstance()->get2DdeviceContext()->DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x,
			this->m_screenCenter.y + distance),
		D2D1::Point2F(
			this->m_screenCenter.x,
			this->m_screenCenter.y + distance + length),
		m_brush.Get(),
		this->m_hitmarkerSize
	);
}
