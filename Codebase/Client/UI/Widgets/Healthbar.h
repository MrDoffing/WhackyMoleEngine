#pragma once
#include "UIComponent.h"

class Healthbar : public UIComponent
{
private:
public:
	Healthbar(GridPosition position, float currentHealthPercentage, float maxHealth) noexcept;
	virtual ~Healthbar() = default;

	void scale() override;
	void update() override;
	void render() override;
};

