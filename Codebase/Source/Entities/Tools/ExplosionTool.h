#pragma once
#include "GameObject.h"
#include "ToolTypes.h"

/* Interface Class */
class ExplosionTool : public GameObject {
private:
	const ExplosionToolType m_toolType;
	bool m_isEquipped = false;

protected:
	virtual void _draw(const float4x4& matrix) override = 0;
	// handles activation/deactivation of tool
	virtual void updateInteraction(double dt) = 0;

public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;

	bool isEquipped() const;
	void setEquipped(bool equipped);
	virtual void onEquipped() {}
	virtual void onUnequipped() {}

	ExplosionToolType getToolType() const;
	// handles updating of tool
	void update(double dt) override;
	virtual void _update(double dt) override = 0;
	// Resets tool back to default state.
	// Safely detach from external objects.
	// Use during player death.
	virtual void reset() = 0;

	ExplosionTool(ExplosionToolType toolType);
	virtual ~ExplosionTool() {}
};

std::unique_ptr<ExplosionTool> CreateExplosionTool(ExplosionToolType toolType);
