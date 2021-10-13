#pragma once
#include "GameObject.h"
class Pickaxe : public GameObject
{
private:
	bool m_hitAnimation =false;
	bool m_rewind = false;
	float t = 0;
	float3 startRot = float3(-5.5f, 0.f, 0.f);
	float3 endRot = float3(-4.5f, 0.f, 0.f);
	void _draw(const float4x4& matrix) override;
public:
	Pickaxe();
	~Pickaxe();

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	void setTransform(float3 pos, float3 rot, float3 scale);
	void startAnimation(bool start);

};