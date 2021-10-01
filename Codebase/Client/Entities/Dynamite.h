#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"

class Dynamite : public GameObject
{
private:
	DrawableMesh m_model;

	void _draw(const float4x4& matrix) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	Dynamite();
};

