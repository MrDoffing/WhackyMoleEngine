#include "pch.h"
#include "Crosshair.h"
#include "UIEvents.h"
#include "Network.h"

Crosshair::CrosshairMode Crosshair::mapToolToMode(WeaponSwitchEvent::ActiveTool tool)
{
	switch (tool)
	{
	case WeaponSwitchEvent::ActiveTool::ExplosiveTool:
		return CrosshairMode::ExplosiveTriangles;
	case WeaponSwitchEvent::ActiveTool::MeleeTool:
	default:
		return CrosshairMode::DotRing;
	}
}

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
	attach<WeaponSwitchEvent>();
	attach<BombFuseAndExplosionEvent>();
	attach<BombCooldownEvent>();
	attach<UpdateKillfeedEvent>();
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
	this->m_screenCenter.x = getAbsolutePositon().m_center.x;
	this->m_screenCenter.y = getAbsolutePositon().m_center.y;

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

	this->m_isKillingBlowHitmarker = false;

	// Start with melee style by default
	applyStyleForActiveTool();

	// Explosive crosshair animation setup
	m_explosiveTipDistanceMax = m_maxCircleSize + 8.0f;
	m_explosiveTipDistanceMin = 0.0f;
	m_explosiveCurrentTipDistance = m_explosiveTipDistanceMax;
}

void Crosshair::updateHitmarker(float dt)
{
	if (this->m_hitmarkerSize > 0)
	{
		this->m_hitmarkerSize -= /*25.0f*/ 60.0f * dt;
	}
	else
	{
		this->m_hitmarkerSize = 0.0f;
		// When hitmarker has faded out, clear killing blow flag
		this->m_isKillingBlowHitmarker = false;
	}
}

void Crosshair::updateCrosshair(float dt)
{
	updateExplosiveAnim(dt);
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
	//this->m_screenCenter.x = static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f;
	//this->m_screenCenter.y = static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f;


	//this->m_crosshairDot = D2D1::Ellipse(
	//	this->m_screenCenter,
	//	this->m_dotSize,
	//	this->m_dotSize
	//);

	//this->m_crosshairCooldownCircle = D2D1::Ellipse(
	//	this->m_screenCenter,
	//	this->m_currentCircleSize,
	//	this->m_currentCircleSize
	//);

	//this->m_crosshairCircle = D2D1::Ellipse(
	//	this->m_screenCenter,
	//	this->m_maxCircleSize,
	//	this->m_maxCircleSize
	//);
}

void Crosshair::draw(const D2D1::Matrix3x2F& transform)
{
	if (m_mode == CrosshairMode::DotRing)
	{
		this->setBrush(this->m_circleColor.m_color, this->m_circleColor.m_opacity);
		Graphics2D::FillEllipse(this->m_crosshairDot, this->m_brush.Get());
		if (m_grappleUIEnabled)
			Graphics2D::DrawEllipse(this->m_crosshairCooldownCircle, this->m_brush.Get());
		Graphics2D::DrawEllipse(this->m_crosshairCircle, this->m_brush.Get());
	}

	if (m_grappleUIEnabled)
		renderGrappleCharges(transform);

	if (m_mode == CrosshairMode::ExplosiveTriangles)
		renderExplosiveCrosshair(transform);

	if (m_grappleUIEnabled && this->m_canReach)
	{
		this->setBrush(this->m_lineColor.m_color, this->m_lineColor.m_opacity);
		this->renderLines();
	}

	// Hitmarker color: match crosshair by default, red on killing blow
	if (m_isKillingBlowHitmarker)
		this->setBrush(this->m_hitmarkerColor.m_color, this->m_hitmarkerColor.m_opacity);
	else
		this->setBrush(this->m_lineColor.m_color, this->m_hitmarkerColor.m_opacity);
	this->renderHitmarker();
}

void Crosshair::onEvent(const Event* e)
{
	UIComponent::onEvent(e);
	EventID id = e->getID();
	if (BombFuseAndExplosionEvent::getEventID() == id)
	{
		const BombFuseAndExplosionEvent* v = static_cast<const BombFuseAndExplosionEvent*>(e);
		m_explosiveFuseActive = true;
		m_explosiveFuseRemaining = v->detonationCountDown;
		m_explosiveFuseTotal = max(v->detonationCountDown, 0.0001f);
	}
	else if (BombCooldownEvent::getEventID() == id)
	{
		const BombCooldownEvent* v = static_cast<const BombCooldownEvent*>(e);
		m_explosiveCooldownPercent = v->percentage;
	}
    else if (UpdateKillfeedEvent::getEventID() == id)
    {
        const UpdateKillfeedEvent* v = static_cast<const UpdateKillfeedEvent*>(e);
        // If local player is the killer, next visible hitmarker should be red
        if (v->killerId == Network::getInstance()->getClientId())
            m_isKillingBlowHitmarker = true;
    }
    else if (RenderHitMarkerEvent::getEventID() == id)
    {
        const RenderHitMarkerEvent* v = static_cast<const RenderHitMarkerEvent*>(e);
        // A fresh hit marker that is not a kill should match the crosshair color
        m_isKillingBlowHitmarker = false;
        if (v->weapontype == NetShared::DamageType::Dynamite)
            m_mode = CrosshairMode::ExplosiveTriangles;
        else
            m_mode = CrosshairMode::DotRing;
        applyStyleForActiveTool();
    }
    if (WeaponSwitchEvent::getEventID() == id)
	{
		const WeaponSwitchEvent* data = static_cast<const WeaponSwitchEvent*>(e);
		m_activeTool = data->activeTool;
        m_mode = mapToolToMode(m_activeTool);
        applyStyleForActiveTool();
	}
}

void Crosshair::applyStyleForActiveTool()
{
	switch (m_mode)
	{
	case CrosshairMode::DotRing:
		m_dotSize = 1.5f;
		m_maxCircleSize = 15.0f;
		m_lineSize = 1.0f;
		m_lineLength = m_maxCircleSize * 0.5f;
		m_linePadding = m_maxCircleSize * 0.5f;
		m_circleColor = Color(0xffffff, 0.4f);
		m_lineColor = Color(0xffffff, 0.8f);
		break;
	case CrosshairMode::ExplosiveTriangles:
		m_dotSize = 1.5f;
		m_maxCircleSize = 15.0f;
		m_lineSize = 1.0f;
		m_lineLength = m_maxCircleSize * 0.5f;
		m_linePadding = m_maxCircleSize * 0.5f;
		m_circleColor = Color(0xffffff, 0.4f);
		m_lineColor = Color(0xffffff, 0.8f);
		break;
	}

	m_currentCircleSize = m_maxCircleSize;
	m_screenCenter.x = getAbsolutePositon().m_center.x;
	m_screenCenter.y = getAbsolutePositon().m_center.y;

	m_crosshairDot = D2D1::Ellipse(
		m_screenCenter,
		m_dotSize,
		m_dotSize
	);

	m_crosshairCooldownCircle = D2D1::Ellipse(
		m_screenCenter,
		m_maxCircleSize,
		m_maxCircleSize
	);

	m_crosshairCircle = D2D1::Ellipse(
		m_screenCenter,
		m_maxCircleSize,
		m_maxCircleSize
	);
}

void Crosshair::updateExplosiveAnim(float dt)
{
	if (m_mode != CrosshairMode::ExplosiveTriangles)
		return;

	if (m_explosiveFuseActive)
	{
		m_explosiveFuseRemaining = max(m_explosiveFuseRemaining - dt, 0.f);
		float t = (m_explosiveFuseTotal > 0.f) ? (m_explosiveFuseRemaining / m_explosiveFuseTotal) : 0.f;
		m_explosiveCurrentTipDistance = m_explosiveTipDistanceMin + (m_explosiveTipDistanceMax - m_explosiveTipDistanceMin) * t;
		if (m_explosiveFuseRemaining <= 0.f)
		{
			m_explosiveFuseActive = false;
			m_explosiveCooldownPercent = 1.f;
		}
	}
	else
	{
		float t = m_explosiveCooldownPercent;
		if (t < 0.f) t = 0.f; else if (t > 1.f) t = 1.f;
		m_explosiveCurrentTipDistance = m_explosiveTipDistanceMin + (m_explosiveTipDistanceMax - m_explosiveTipDistanceMin) * (1.f - t);
	}
}

void Crosshair::renderExplosiveCrosshair(const D2D1::Matrix3x2F& transform)
{
	// Three triangular wedges around the center, animated inward/outward
	const float tipDistanceFromCenter = m_explosiveCurrentTipDistance; // animated value
	const float baseDistanceFromCenter = tipDistanceFromCenter + m_explosiveBaseLength;
	const float baseHalfWidth = m_explosiveBaseHalfWidth;

	struct Vertex { float x, y; };
	auto makeTriangle = [&](float angleDeg)
	{
		float rad = DirectX::XMConvertToRadians(angleDeg);
		float cosA = cosf(rad);
		float sinA = sinf(rad);

		float cx = m_screenCenter.x;
		float cy = m_screenCenter.y;

		// Direction vector for this arm
		float dx = cosA;
		float dy = sinA;

		// Orthogonal vector for width
		float ox = -dy;
		float oy = dx;

		// Define a triangle pointing inward toward center
		Vertex tip   { cx + dx * (tipDistanceFromCenter),            cy + dy * (tipDistanceFromCenter) };
		Vertex baseL { cx + dx * (baseDistanceFromCenter) + ox * baseHalfWidth, cy + dy * (baseDistanceFromCenter) + oy * baseHalfWidth };
		Vertex baseR { cx + dx * (baseDistanceFromCenter) - ox * baseHalfWidth, cy + dy * (baseDistanceFromCenter) - oy * baseHalfWidth };

		Microsoft::WRL::ComPtr<ID2D1PathGeometry> geom;
		Microsoft::WRL::ComPtr<ID2D1GeometrySink> sink;
		if (Graphics2DFactory::CreatePathGeometry(geom.GetAddressOf()) == S_OK)
		{
			if (geom->Open(sink.GetAddressOf()) == S_OK)
			{
				sink->BeginFigure(D2D1::Point2F(baseL.x, baseL.y), D2D1_FIGURE_BEGIN_FILLED);
				sink->AddLine(D2D1::Point2F(tip.x, tip.y));
				sink->AddLine(D2D1::Point2F(baseR.x, baseR.y));
				sink->EndFigure(D2D1_FIGURE_END_CLOSED);
				sink->Close();
				setBrush(m_lineColor); // use line color for fill for strong visibility
				Graphics2D::FillGeometry(geom.Get(), m_brush.Get());
			}
		}
	};

	// Angles around the center; triangles point inward
	makeTriangle(90.0f);  // bottom-center
	makeTriangle(270.0f);  // top-center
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