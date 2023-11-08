#include "pch.h"
#include "ClusterBomb.h"
#include "scene.h"

void ClusterBomb::explode()
{
	Dynamite::explode();
	if (m_owner == Client::getInstance()->getClientId())
	{
		Scene* scene = getScene();
		float3 force;
		int nrBombs = 6;
		for (size_t i = 0; i < nrBombs; i++)
		{
			std::shared_ptr<Dynamite> bomb = scene->createGameObject<Dynamite>();
			force = float3(RandomFloat(-1.f, 1.f), RandomFloat(-0.1f, 3.f), RandomFloat(-1.f, 1.f));
			physx::PxVec3 badFloat3 = static_cast<physx::PxRigidDynamic*>(getActor())->getLinearVelocity();
			float3 goodFloat3(badFloat3.x, badFloat3.y, badFloat3.z);
			force += goodFloat3 * 0.1f;
			force *= 2.0f;
			bomb->addForce(force);

			force.Normalize();

			bomb->setPosition(getPosition() + force * 0.1f);
			bomb->setColor(getColor());
			bomb->setScale(float3(0.5f));

			bomb->InitPhysics();
			float igniteTimeStep = (0.9f - 0.4f) / nrBombs;
			float igniteTime = 0.4f + igniteTimeStep * i;
			bomb->igniteFuse(igniteTime);
			bomb->setOwner(getOwner());
			bomb->setParticleName("explosion_clusterOffShoots");
			bomb->setBlastDamage((int)(getBlastDamage() * 0.5f));
			bomb->setBlastRadius(getBlastRadius());
			bomb->setBlastForce(getBlastForce() * 0.5f);

			bomb->setColor(Client::getInstance()->m_playerColor);
			bomb->setOwner(Client::getInstance()->getClientId());
			//bomb->setDynamiteId(std::stoi(std::to_string(Client::getInstance()->getClientId()) + std::to_string(m_dynamiteId) + std::to_string(i)));
			bomb->setDynamiteNetworkId(Client::getInstance()->generateNetworkId());
			Client::getInstance()->addToClientDynamites(bomb);
		}
	}
	
}

ClusterBomb::ClusterBomb(float blastForce, float blastRadius, int blastDamage)
	: Dynamite(blastForce, blastRadius, blastDamage)
{
	setMeshName("bomb_cluster.fbx");
	setParticleName("explosion_cluster");
}

ClusterBomb::~ClusterBomb()
{
}
