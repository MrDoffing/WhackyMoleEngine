#pragma once
#include "SceneItem.h"
#include "GameObject.h"

enum class ExplosionToolType : UINT8 {
	Dynamite,
	DetonableSticky,
};

/* Interface Class */
class ExplosionTool : public GameObject {
private:
	const ExplosionToolType m_toolType;

protected:
	virtual void _draw(const float4x4& matrix) override = 0;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	ExplosionToolType getToolType() const;
	// handles activation/deactivation of tool
	virtual void updateInteraction(double dt) = 0;
	// handles updating of tool
	virtual void _update(double dt) override = 0;
	// Resets tool back to default state.
	// Safely detach from external objects.
	// Use during player death.
	virtual void reset() = 0;

	ExplosionTool(ExplosionToolType toolType);
	virtual ~ExplosionTool() {}
};

std::unique_ptr<ExplosionTool> CreateExplosionTool(ExplosionToolType toolType);
