#pragma once
#include "UIComponent.h"

class Crosshair : public UIComponent
{
private:
public:
	Crosshair() noexcept;
	virtual ~Crosshair() = default;

	void scale() override;
	void update() override;
	void render() override;
};