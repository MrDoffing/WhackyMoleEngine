#pragma once
#include "GameObject.h"

class MineralHotspot : public GameObject
{
private:
	enum Message {
		Init
	};

	float m_radius = 0;
	float m_mineralQuantityFromStart = 0.f;
	const float m_minimumQuantityPerc = 0.2f; // percentage of voxels that needs to have minerals for object to persist.

private:
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	void onInternalMessage(int type, DataStream& message) override;
	
public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;

	void init(float radius);

	MineralHotspot();
};