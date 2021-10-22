#pragma once
#include "GameObject.h"
#include "AudioController.h"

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

	bool m_ignited;
	bool m_haveExploded;
	double m_detonationCountDown;
	double m_detonationTime;

	bool m_flashingWarningColor;
	double m_flashTime;
	double m_curFlashTime;
	float m_flashPoint;

	float m_blastRadius;
	float m_blastForce;

	//Audio stuff
	SoundID m_explosionSoundID;
	SoundID m_fuseSoundID;

	//Network ID of client throwing the bomb
	int m_owner = 0;

	void _draw(const float4x4& matrix) override;
	void explode();

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;
	void igniteFuse(double detonationTime);
	bool haveExploded(Explosion& explosion);
	void setColor(float3 c);
	float3 getColor() const;

	void setOwner(int id);
	int getOwner() const;

	physx::PxSweepBuffer hitscanSphere();
	void checkForMinerals();
	void giveMineralToPlayer();

	Dynamite(float blastForce = 70.0f, float blastRadius = 1.0f);
	~Dynamite();
};

