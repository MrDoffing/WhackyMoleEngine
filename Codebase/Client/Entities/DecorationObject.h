#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "SoundEntity.h"

class DecorationObject : public GameObject
{
private:
	int m_decorId = -1; // not generate from NetworkIdSystem

	// shake variables
	float m_shakeDuration = -1;
	float m_shakeIntensity = 0;
	float m_shakeFade = 0;
	float3 m_shake = float3(0, 0, 0);
	DrawableMesh m_mesh;
	SoundEntity m_destructionSound;

private:
	void shake();
	void _draw(const float4x4& matrix) override;
	void spawnParticlesHit();
	void spawnParticlesDestruction();
public:
	DecorationObject();
	~DecorationObject();

	int getDecorId() const;
	void setDecorId(int id);

	std::string getModelName() const;
	void setModelName(std::string name);
	void setDestructionSoundName(std::string name);
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	void takeDamage(bool byBomb, bool networkDamage = false);
		
	// for shake
	void update(double dt);
};

