#pragma once
#include "UIComponent.h"
class DropDownSelection : public UIComponent
{
private:
public:
	DropDownSelection() noexcept;
	virtual ~DropDownSelection() = default;

	void update() override;
	void render() override;
};

