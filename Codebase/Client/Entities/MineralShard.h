#pragma once
#include "GameObject.h"
class MineralShard: public GameObject
{
private:
	std::string m_modelName;
	float3 m_color;
	physx::PxRigidDynamic* m_actor;
	physx::PxScene *m_scene;
	void _draw(const float4x4& matrix) override;

public: 
	MineralShard();
	MineralShard(float3 pos);
	~MineralShard();

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	void initActor(physx::PxPhysics* physics, physx::PxScene* scene);
	void setModel(std::string modelName);
	void setColor(float3 color);

};

