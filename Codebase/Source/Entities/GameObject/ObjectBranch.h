#pragma once
#include "GameObject.h"

class ObjectBranch : public GameObject {
private:

private:
	void _draw(const float4x4& matrix) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void imgui_edit() override;

	ObjectBranch();
};