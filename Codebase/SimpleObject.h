#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"

class SimpleObject : public GameObject
{
private:
	DrawableMesh m_mesh;

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	bool load(std::string fbx);

	SimpleObject();
};

