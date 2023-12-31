#include "pch.h"
#include "ClusterBomb.h"
#include "scene.h"

void ClusterBomb::explode()
{
	Dynamite::explode();
	if (isHost())
	{
		Scene* scene = getScene();
		float3 force;
		int nrBombs = 6;
		for (size_t i = 0; i < nrBombs; i++)
		{
			force = float3(RandomFloat(-1.f, 1.f), RandomFloat(-0.1f, 3.f), RandomFloat(-1.f, 1.f));
			physx::PxVec3 pxVelocity = static_cast<physx::PxRigidDynamic*>(getActor())->getLinearVelocity();
			float3 velocity(pxVelocity.x, pxVelocity.y, pxVelocity.z);
			force += velocity * 0.1f;
			force *= 2.0f;

			float3 bombPos = getPosition() + Normalize(force) * 0.1f;
			float3 bombScale = float3::One * 0.5f;
			Dynamite* bomb = static_cast<Dynamite*>(scene->createNetworkGameObject(Scene::NetworkClass::NOT_Bomb, bombPos, DirectX::SimpleMath::Quaternion::Identity, bombScale).get());
			
			bool isClusterChild = true;
			bomb->init(getOwner(), BombType::ClusterChild);

			bomb->addForce(force);

			bomb->setColor(getColor());

			float igniteTimeStep = (0.9f - 0.4f) / nrBombs;
			float igniteTime = 0.4f + igniteTimeStep * i;
			bomb->ignite(igniteTime);
		}
	}
	
}

ClusterBomb::ClusterBomb() : Dynamite()
{
	setMeshName("bomb_cluster.fbx");
	setParticleName("explosion_cluster");
}

ClusterBomb::~ClusterBomb()
{
}
