#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"

class ImpenetrableBox : public GameObject
{
private:
	float3 m_borderColor = float3(0.18f, 0.15f, 0.15f);
	DrawableMesh m_mesh;

private:
	void _draw(const float4x4& matrix) override;

	void createCollisionShape(float3 scale);
public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void setColor(float3 color) { m_mesh.setColor(color); }

	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	ImpenetrableBox(float3 position = float3(0.f), float3 scale = float3(1.f));
};

