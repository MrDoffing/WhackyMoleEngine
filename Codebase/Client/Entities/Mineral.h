#pragma once
#include "GameObject.h"
#include "PointLight.h"
#include "DrawableMesh.h"
#include "AudioController.h"

#define NR_OF_MINERALS_PER_PLAYER 80

class Mineral : public GameObject
{
private:
	int m_health;
	std::string m_modelName;
	DrawableMesh m_mesh;
	float3 m_color;

	void _draw(const float4x4& matrix) override;

	// Mineral shake variables
	float m_shakeDuration = 0;
	float m_shakeIntensity = 0;
	float m_shakeFade = 0;
	float3 m_shake = float3(0, 0, 0);

	PointLight m_light;

	//Network sync
	int m_networkId = 0;

	//Audio stuff
	SoundID m_mineralSound;

public:
	 Mineral();
	~Mineral();

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	void setHitbox();
	void setModel(std::string modelName);
	void setColor(float3 color);
	
	void setNetworkId(int id);
	int getNetworkId() const;
	
	void takeDamage(int damage, bool networkDamage = false);
	void initLight();
	PointLight& getLight();
	float3 getColor() const;

	int getHealth();
	void spawnShard();

	bool mineralRaycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	void shake();
};