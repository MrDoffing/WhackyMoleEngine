#pragma once
#include "UIComponent.h"

class PlainSquare : public UIComponent
{
private:
public:
	PlainSquare() noexcept;
	virtual ~PlainSquare() = default;

	void scale() override;
	void update() override;
	void render() override;
};