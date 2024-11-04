#include "pch.h"
#include "Crosshair.h"

void Crosshair::renderLines()
{
	Color col = Color(0xffffff, 0.7f);
	this->setBrush(col);

	// The horizontal lines
	Graphics2D::DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding,
			this->m_screenCenter.y + this->m_maxCircleSize + this->m_linePadding),
		m_brush.Get(),
		this->m_lineSize
	);

	Graphics2D::DrawLine(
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
	Graphics2D::DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		D2D1::Point2F(
			this->m_screenCenter.x - this->m_maxCircleSize - this->m_linePadding + this->m_lineLength,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		m_brush.Get(),
		this->m_lineSize
	);

	Graphics2D::DrawLine(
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
	Graphics2D::DrawLine(
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_linePadding,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		D2D1::Point2F(
			this->m_screenCenter.x + this->m_maxCircleSize + this->m_linePadding - this->m_lineLength,
			this->m_screenCenter.y - this->m_maxCircleSize - this->m_linePadding),
		m_brush.Get(),
		this->m_lineSize
	);

	Graphics2D::DrawLine(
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

void Crosshair::renderGrappleCharges(const D2D1::Matrix3x2F& transform)
{
	float radius = 5.f;
	float basePadding = 32.f;
	float stepPadding = 15.f;

	float charge = m_charge;

	enum class DotState {
		Charged,
		Charging,
		Empty
	};

	const Color col_white_07 = Color(0xffffff, 0.7f);
	const Color col_white_04 = Color(0xffffff, 0.4f);
	const Color col_red_07 = Color(float3(1.0f, 0, 0), 0.7f);
	const Color col_red_04 = Color(float3(1.0f, 0, 0), 0.4f);
	const Color col_invisible = Color(0xffffff, 0.f);

	for (int i = 0; i < m_maxCharges; i++)
	{
		DotState state = DotState::Empty;
		if (i < m_remainingCharges)
			state = DotState::Charged;
		else if (i < m_remainingCharges + 1 && charge != 0)
			state = DotState::Charging;

		float circleRadius_inner = radius;
		float circleRadius_outer = radius;
		Color dotOutlineColor = col_white_07;
		Color dotFilledColor = col_white_07;
		switch (state)
		{
		case DotState::Charged:
			dotOutlineColor = col_white_07;
			dotFilledColor = col_white_07;
			break;
		case DotState::Charging:
			dotOutlineColor = col_red_04;
			dotFilledColor = col_red_04;
			circleRadius_inner = radius * charge;
			break;
		case DotState::Empty:
			dotOutlineColor = col_red_04;
			dotFilledColor = col_invisible;
			break;
		}

		// outline dots
		this->setBrush(dotOutlineColor);
		Graphics2D::DrawEllipse(
			D2D1::Ellipse(
				D2D1::Point2F(m_screenCenter.x + (basePadding + stepPadding * i), m_screenCenter.y),
				circleRadius_outer,
				circleRadius_outer
			),
			this->m_brush.Get());
		Graphics2D::DrawEllipse(
			D2D1::Ellipse(
				D2D1::Point2F(m_screenCenter.x - (basePadding + stepPadding * i), m_screenCenter.y),
				circleRadius_outer,
				circleRadius_outer
			),
			this->m_brush.Get());

		// filled dots
		if (dotFilledColor.m_opacity > 0.f) {
			this->setBrush(dotFilledColor);
			Graphics2D::FillEllipse(
				D2D1::Ellipse(
					D2D1::Point2F(m_screenCenter.x + (basePadding + stepPadding * i), m_screenCenter.y),
					circleRadius_inner,
					circleRadius_inner
				),
				this->m_brush.Get());

			Graphics2D::FillEllipse(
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
	this->m_hitmarkerMaxLineSize = 8.f;//5.0f;
	this->m_hitmarkerSize = 0.0f;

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

	this->m_hitmarkerColor = 0xff0000;
	this->m_hitmarkerColor.m_opacity = 0.8f;

}

void Crosshair::updateHitmarker(double dt)
{
	if (this->m_hitmarkerSize > 0)
	{
		this->m_hitmarkerSize -= /*25.0f*/ 60.0f * (float)dt;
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
	m_grappleUIEnabled = true; // enable grapple UI
	this->m_canReach = reach;
}

void Crosshair::updateFeedback(float percentage)
{
	m_grappleUIEnabled = true; // enable grapple UI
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
	m_grappleUIEnabled = true; // enable grapple UI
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

void Crosshair::draw(const D2D1::Matrix3x2F& transform)
{
	this->setBrush(this->m_circleColor.m_color, this->m_circleColor.m_opacity);
	Graphics2D::FillEllipse(this->m_crosshairDot, this->m_brush.Get());
	if (m_grappleUIEnabled)
		Graphics2D::DrawEllipse(this->m_crosshairCooldownCircle, this->m_brush.Get());
	Graphics2D::DrawEllipse(this->m_crosshairCircle, this->m_brush.Get());

	if (m_grappleUIEnabled)
		renderGrappleCharges(transform);

	if (m_grappleUIEnabled && this->m_canReach)
	{
		this->setBrush(this->m_lineColor.m_color, this->m_lineColor.m_opacity);
		this->renderLines();

		this->setBrush(this->m_hitmarkerColor.m_color, this->m_hitmarkerColor.m_opacity);
		this->renderHitmarker();
	}
}

void Crosshair::renderHitmarker()
{
	float distance = 30;
	float length = 10;

	if (m_crosshairType == NetShared::DamageType::Dynamite)
	{
		// Top
		Graphics2D::DrawLine(
			D2D1::Point2F(
				this->m_screenCenter.x + distance,
				this->m_screenCenter.y - distance),
			D2D1::Point2F(
				this->m_screenCenter.x + distance + length,
				this->m_screenCenter.y - distance - length),
			m_brush.Get(),
			this->m_hitmarkerSize
		);

		// Left
		Graphics2D::DrawLine(
			D2D1::Point2F(
				this->m_screenCenter.x - distance,
				this->m_screenCenter.y - distance),
			D2D1::Point2F(
				this->m_screenCenter.x - distance - length,
				this->m_screenCenter.y - distance - length),
			m_brush.Get(),
			this->m_hitmarkerSize
		);

		// Bottom
		Graphics2D::DrawLine(
			D2D1::Point2F(
				this->m_screenCenter.x,
				this->m_screenCenter.y + distance),
			D2D1::Point2F(
				this->m_screenCenter.x,
				this->m_screenCenter.y + length),
			m_brush.Get(),
			this->m_hitmarkerSize
		);
	}
	else
	{
		// Top
		Graphics2D::DrawLine(
			D2D1::Point2F(
				this->m_screenCenter.x + distance,
				this->m_screenCenter.y - distance),
			D2D1::Point2F(
				this->m_screenCenter.x + distance + length,
				this->m_screenCenter.y - distance - length),
			m_brush.Get(),
			this->m_hitmarkerSize
		);

		// Left
		Graphics2D::DrawLine(
			D2D1::Point2F(
				this->m_screenCenter.x - distance,
				this->m_screenCenter.y - distance),
			D2D1::Point2F(
				this->m_screenCenter.x - distance - length,
				this->m_screenCenter.y - distance - length),
			m_brush.Get(),
			this->m_hitmarkerSize
		);

		// Right
		Graphics2D::DrawLine(
			D2D1::Point2F(
				this->m_screenCenter.x + distance,
				this->m_screenCenter.y + distance),
			D2D1::Point2F(
				this->m_screenCenter.x + distance + length,
				this->m_screenCenter.y + distance + length),
			m_brush.Get(),
			this->m_hitmarkerSize
		);

		// Bottom
		Graphics2D::DrawLine(
			D2D1::Point2F(
				this->m_screenCenter.x - distance,
				this->m_screenCenter.y + distance),
			D2D1::Point2F(
				this->m_screenCenter.x - distance - length,
				this->m_screenCenter.y + distance + length),
			m_brush.Get(),
			this->m_hitmarkerSize
		);
	}

	//// Top
	//Graphics2D::DrawLine(
	//	D2D1::Point2F(
	//		this->m_screenCenter.x,
	//		this->m_screenCenter.y - distance),
	//	D2D1::Point2F(
	//		this->m_screenCenter.x,
	//		this->m_screenCenter.y - distance - length),
	//	m_brush.Get(),
	//	this->m_hitmarkerSize
	//);

	//// Left
	//Graphics2D::DrawLine(
	//	D2D1::Point2F(
	//		this->m_screenCenter.x - distance,
	//		this->m_screenCenter.y),
	//	D2D1::Point2F(
	//		this->m_screenCenter.x - distance - length,
	//		this->m_screenCenter.y),
	//	m_brush.Get(),
	//	this->m_hitmarkerSize
	//);

	//// Right
	//Graphics2D::DrawLine(
	//	D2D1::Point2F(
	//		this->m_screenCenter.x + distance,
	//		this->m_screenCenter.y),
	//	D2D1::Point2F(
	//		this->m_screenCenter.x + distance + length,
	//		this->m_screenCenter.y),
	//	m_brush.Get(),
	//	this->m_hitmarkerSize
	//);

	//// Bottom
	//Graphics2D::DrawLine(
	//	D2D1::Point2F(
	//		this->m_screenCenter.x,
	//		this->m_screenCenter.y + distance),
	//	D2D1::Point2F(
	//		this->m_screenCenter.x,
	//		this->m_screenCenter.y + distance + length),
	//	m_brush.Get(),
	//	this->m_hitmarkerSize
	//);
}

void Crosshair::setCrosshairType(NetShared::DamageType type)
{
	m_crosshairType = type;
}