#include "pch.h"
#include "ClusterBomb.h"
#include "scene.h"

void ClusterBomb::explode()
{
	Dynamite::explode();
	Scene* scene = getScene();
	float3 force;
	for (size_t i = 0; i < 6; i++)
	{
		std::shared_ptr<Dynamite> bomb = scene->createGameObject<Dynamite>();
		force = float3(RandomFloat(-1.f, 1.f), RandomFloat(-0.1f, 3.f), RandomFloat(-1.f, 1.f));
		physx::PxVec3 badFloat3 = static_cast<physx::PxRigidDynamic*>(getActor())->getLinearVelocity();
		float3 goodFloat3(badFloat3.x, badFloat3.y, badFloat3.z);
		force += goodFloat3*0.1;
		bomb->addForce(force);

		bomb->setPosition(getPosition());

		bomb->InitPhysics();
		bomb->setColor(getColor());
		bomb->igniteFuse(0.7f);
		bomb->setOwner(getOwner());
		//m_scene.m_heldDynamite->setDynamiteId(std::stoi(std::to_string(Client::getInstance()->m_clientId) + std::to_string(m_dynamiteCounter++)));

	}
}

ClusterBomb::ClusterBomb(float blastForce, float blastRadius, int blastDamage)
	: Dynamite(blastForce, blastRadius, blastDamage)
{
	setMeshName("bomb_cluster.fbx");
}

ClusterBomb::~ClusterBomb()
{
}
