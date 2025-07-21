#pragma once
#include "GameObject.h"
#include "SpotLight.h"
#include "DrawableMesh.h"
#include "DrawableAnimation.h"
#include "Palette.h"

class DepositStationSpotlight : public GameObject
{
public:
	enum SpotlightState {
		Inactive = 0,
		Available,
		Depositing,
		Contested,
		Count
	};

private:
	
	const float3 m_spotLightColors[4] = {
		GamePalette::DepositStationLight::Off.getRGB(),
		GamePalette::DepositStationLight::Yellow.getRGB(),
		GamePalette::DepositStationLight::Green.getRGB(),
		GamePalette::DepositStationLight::Red.getRGB(),
		/*
		float3(0.0f, 0.0f, 0.0f), // Off
		float3(1.0f, 1.0f, 0.8f), // Yellow
		float3(0.3f, 1.0f, 0.3f), // Green
		float3(0.8f, 0.0f, 0.0f)  // Red
		*/
	};

	const std::string m_spotLightMeshNames[4] = { 
		"BankSpotlightOff.fbx",
		"BankSpotlight.fbx",
		"BankSpotlightGreen.fbx",
		"BankSpotlightRed.fbx"
	};

	SpotlightState m_currentState = SpotlightState::Inactive;
	int m_currentMeshIndex = 0;

	DrawableMesh m_spotLightMeshs[4];
	Spotlight m_spotLight;
	float3 m_animationDirEnd;
	float3 m_animationDirStart;
	float2 m_animationRange;
	float m_animationTime = 0.0f;

	const float m_blinkTime = 0.5f;
	float m_currentBlinkTime = 0.0f;
	bool m_blinkRed = false;

	void updateSpotlightAnimationDirections();
	void updateAnimation(double dt);

	void _draw(const float4x4& matrix) override;

public:
	DepositStationSpotlight();
	~DepositStationSpotlight();

	void initSpotLight(float3 position, float3 direction, float2 animRange);
	void setState(SpotlightState state);

	void draw(const float4x4& matrix) override;
	void update(double dt) override;

	DirectX::BoundingBox getLocalBoundingBox() const override;
};

