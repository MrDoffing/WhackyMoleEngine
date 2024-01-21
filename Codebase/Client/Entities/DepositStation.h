#pragma once
#include "GameObject.h"
#include "SpotLight.h"
#include "DrawableMesh.h"
#include "DrawableAnimation.h"
#include "Sound.h"

class DepositStation : public GameObject
{
private:
	bool m_withinDistance;
	DrawableMesh m_mesh;
	float3 m_color;

	int m_storedMinerals = 0;	// Total amount of minerals stored in station. Used for pile animation
	int m_stationInventory = 0;
	int m_stationCapacity = 40;
	float m_stationRadius;

	const float m_minDepositRate = 0.4f; // Inital interval between deposits in seconds
	const float m_maxDepositRate = 0.12f; // Interval between deposits in seconds
	float m_depositRate = m_minDepositRate; //Interval between deposits. Decreases when large number of minerals are deposited
	float m_depositTimer = 0.0f;
	int m_originalInventory = 0; //Inventory when the player started to deposit
	int m_depositNumber = 0; //Number of minerals deposited in current deposit session
	bool m_depositing = false;

	bool m_active = false;
	const double m_inactiveDuration = 30.0;
	double m_inactiveTimer = 0.0;

	Sound m_depositDeniedSound;
	Sound m_depositAvailableSound;

	DrawableMesh m_spotLightMesh[2];
	Spotlight m_spotLight[2]; 
	float3 m_animationDirEnd[2];
	float3 m_animationDirStart[2];
	float m_animationTime;

	float m_mapHeight = 0;	// Height of map. (mc.scale.y) Used for creating chain into ceiling

	DrawableAnimation m_pileAnimation;
	float m_depositedAmountTotalAnimated = 0.f;	// The amount of minerals that has been animated. Trails after m_storedMinerals for softer animation

	
	void updateSpotlightAnimationDirections();
	void updateSpotlights(double dt);
	void updatePileAnimation(double dt);
	void sendInteractUIEvent();
	void _draw(const float4x4& matrix) override;
public:
	DepositStation(float3 position = float3(0.0f, 0.0f, 0.0f), float levelHeight = 20.f);
	~DepositStation();

	void update(double dt) override;
	void initSpotLights();
	
	DirectX::BoundingBox getLocalBoundingBox() const override;
	
	bool getActive() const;
	void closeStation();
	void updateInventory(int inventory, int capacity);
	std::wstring getInventory();

	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

};

