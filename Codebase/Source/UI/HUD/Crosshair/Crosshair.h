#pragma once
#include "UIComponent.h"
#include "NetworkUtility.h"

class Crosshair : public UIComponent
{
private:
    enum class CrosshairMode {
        DotRing,               // default: small dot + ring + grapple brackets
        ExplosiveTriangles     // explosive tool: three animated triangles
    } m_mode = CrosshairMode::DotRing;
	bool m_grappleUIEnabled = false;

	float m_lineSize;
	float m_lineLength;
	float m_linePadding;
	float m_dotSize;
	float m_maxCircleSize; // general crosshair ring size
	float m_currentCircleSize;

	D2D1_POINT_2F m_screenCenter;
	D2D1_ELLIPSE m_crosshairDot;
	D2D1_ELLIPSE m_crosshairCooldownCircle;
	D2D1_ELLIPSE m_crosshairCircle;

	float2 m_hitmarkerAnimation;
	float m_hitmarkerMaxLineSize;
	float m_hitmarkerSize;

	Color m_circleColor;
	Color m_lineColor;
	Color m_hitmarkerColor;
	bool m_canReach;
	// If true, render hitmarker as killing blow (red)
	bool m_isKillingBlowHitmarker = false;

	int m_maxCharges = 3;
	int m_remainingCharges = 3;
	float m_charge = 0.f;

	NetShared::DamageType m_crosshairType;

	// Explosive crosshair animation
	bool m_explosiveFuseActive = false;
	float m_explosiveFuseRemaining = 0.f;
	float m_explosiveFuseTotal = 0.f;
	float m_explosiveCooldownPercent = 0.f; // from BombCooldownEvent (1->0)
	float m_explosiveTipDistanceMin = 0.f; // tip distance at fuse end (touch center)
	float m_explosiveTipDistanceMax = 0.f; // tip distance at rest
	float m_explosiveBaseLength = 16.0f; // distance from tip to base along arm
	float m_explosiveBaseHalfWidth = 9.0f; // base half width
	float m_explosiveCurrentTipDistance = 0.f;
	WeaponSwitchEvent::ActiveTool m_activeTool = WeaponSwitchEvent::ActiveTool::MeleeTool;


	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
	void renderHitmarker();
	void renderLines();
	void renderGrappleCharges(const D2D1::Matrix3x2F& transform);
	void renderExplosiveCrosshair(const D2D1::Matrix3x2F& transform);
public:
	Crosshair() noexcept;
	virtual ~Crosshair() = default;

	void updateHitmarker(float dt);
	void updateCrosshair(float dt);
	void resetHitmarker();

	void showCanReachFeedback(bool reach);
	void updateFeedback(float percentage);

	void setGrappleCharges(int charges);
	void setCrosshairType(NetShared::DamageType type);

	void onEvent(const Event* e) override;
private:
	void applyStyleForActiveTool();
	void updateExplosiveAnim(float dt);
    static CrosshairMode mapToolToMode(WeaponSwitchEvent::ActiveTool tool);
};