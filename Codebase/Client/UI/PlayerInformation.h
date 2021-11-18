#pragma once
#include "Widgets/UIComponent.h"
#include "Widgets/Text.h"

class PlayerInformation : public UIComponent
{
private:
	void scale() override;
	void update() override;
	void draw() override;
public:
	PlayerInformation(GridPosition position) noexcept;
	virtual ~PlayerInformation() = default;
};