#pragma once
#include "GameObject.h"
#include "Light.h"

#define NR_OF_MINERALS_PER_PLAYER 80

class Mineral : public GameObject
{
private:
	int m_health;
	std::string m_modelName;
	float3 m_color;
	physx::PxRigidStatic* m_actor = nullptr;

	void _draw(const float4x4& matrix) override;

	// Mineral shake variables
	float m_shakeDuration = 0;
	float m_shakeIntensity = 0;
	float m_shakeFade = 0;
	float3 m_shake = float3(0, 0, 0);

	//Network sync
	int m_networkId = 0;


	Light m_light;
public:
	 Mineral();
	~Mineral();

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	void initActor();
	void setModel(std::string modelName);
	void setColor(float3 color);
	
	void setNetworkId(int id);
	int getNetworkId() const;
	
	void takeDamage(int damage, bool networkDamage = false);
	void initLight();
	Light& getLight();
	float3 getColor() const;

	int getHealth();
	void spawnShard();

	void shake();
};