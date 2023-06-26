#pragma once
#include "GameObject.h"
#include "DrawableAnimation.h"

class AnimationObject : public GameObject {
private:
	DrawableAnimation m_animation;

	struct ImGuiEditInfo {
		std::string animName;
	} editInfo;

private:
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	void read_sceneNode_internal(std::ifstream& file) override;
	void write_sceneNode_internal(std::ofstream& file) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	DrawableAnimation& getAnimation();
	const DrawableAnimation& getAnimation() const;

	void imgui_edit() override;

	AnimationObject();
};