#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Profiler.h"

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

	//Network ID of client throwing the bomb
	int m_owner;

	//-------- PhysX stuff --------//
	bool m_physicsActive;

	physx::PxRigidDynamic* m_actor;
	//std::vector<physx::PxShape*> m_collisionMeshes;
	//-----------------------------//

	physx::PxScene* m_scene = nullptr; //For removing actors - Blame Filip

	void _draw(const float4x4& matrix) override;
	void explode();

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;
	//void attachCollisionMesh(physx::PxShape& shape);
	void activatePhysics(physx::PxScene* scene, physx::PxPhysics* physics);
	void addForce(float3 force);
	void igniteFuse(double detonationTime);
	bool haveExploded(Explosion& explosion);
	void setColor(float3 c);
	float3 getColor() const;

	void setOwner(int id);
	int getOwner() const;


	Dynamite(float blastForce = 0.5f, float blastRadius = 1.0f);
	~Dynamite();
};

