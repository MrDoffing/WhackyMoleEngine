#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "ParticleSystem.h"
#include "Sound.h"
#include "NetworkUtility.h"

struct Explosion
{
	float3 position = float3(0.0f, 0.0f, 0.0f);
	float blastRadius = 0.0f;
	float blastForce = 0.0f;
};

class Dynamite : public GameObject
{
private:
	std::string m_modelName;
	float3 m_color;
	float3 m_flashColor;
	float3 m_currentColor;

	float m_scale = 0.6f;

	float3 m_targetPos = float3(0, 0, 0);

	bool m_ignited;
	bool m_haveExploded;
	bool m_held;
	double m_detonationCountDown;
	double m_detonationTime;

	bool m_flashingWarningColor;
	double m_flashTime;
	double m_curFlashTime;
	float m_flashPoint;

	float m_blastRadius;
	float m_blastForce;
	int m_blastDamage;
	const float m_blastDamage_fatal = 3.f / 3;
	const float m_blastDamage_heavy = 2.f / 3;
	const float m_blastDamage_light = 1.f / 3;

	// Particles
	std::shared_ptr<ParticleSystem> m_explosionParticles;
	std::shared_ptr<ParticleSystem> m_fuseParticles;
	std::string m_particleName = "explosionV2";

	// fuse
	DrawableMesh m_fuse;
	const float3 m_fuseOffset = float3(0, 0.135f, 0);
	const float3 m_fuseOffset2 = float3(0, 0.028f, 0);
	const DirectX::SimpleMath::Quaternion m_fuseRotOffset = DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(float3(0, 0, 1), 54.5f / 180.f * float(M_PI));
	const float3 m_fuseTipOffset = float3(0.0895f, 0.195f, 0.01f) - m_fuseOffset;

	// Sounds
	Sound m_explosionSound;
	Sound m_fuseSound;

	void setExplosionParticles();
	void _draw(const float4x4& matrix) override;
	void giveMineralToPlayer(int amount);

protected:
	//Network ID of client throwing the bomb
	ClientID m_owner = CLIENT_ID_NULL;
	NetworkID m_dynamiteNetworkId = NETWORK_ID_NULL;
	
	float getExplosionDamageByDistance(float distanceToExplosion) const;
	virtual void explode();
	void setMeshName(std::string name);
public:
	void InitPhysics();

	void update(double dt) override;

	DirectX::BoundingBox getLocalBoundingBox() const override;

	void lerpToPos(float3 pos);
	void jumpToPos(float3 pos);

	void igniteFuse(double detonationTime);
	float getFuseTimer() const;
	bool haveExploded(Explosion& explosion);
	bool haveExploded() const;
	void setColor(float3 c);
	float3 getColor() const;
	void setParticleName(std::string name);
	void setBlastRadius(float blastRadius);
	void setBlastForce(float blastForce);
	void setBlastDamage(int blastDamage);
	float getBlastRadius() const;
	float getBlastForce() const;
	int getBlastDamage() const;

	virtual bool isClusterBomb() { return false; }

	void setOwner(ClientID id);
	ClientID getOwner() const;

	float getDetonationTime();

	void setHeld(bool held);
	
	void setDynamiteNetworkId(NetworkID id);
	NetworkID getDynamiteNetworkId();

	Dynamite(float blastForce = 700.0f, float blastRadius = 1.1f, int blastDamage = 90);
	~Dynamite();
};

