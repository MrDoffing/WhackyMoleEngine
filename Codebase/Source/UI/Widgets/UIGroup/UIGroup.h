#pragma once
#include "UIComponent.h"

/*
* Completely empty UIComponent widget to act as a folder for sub widgets.
 */
class UIGroup : public UIComponent
{
private:
	void refreshUI() override;
	void draw(const D2D1::Matrix3x2F& transform) override;

public:

	static std::shared_ptr<UIGroup> Create(std::shared_ptr<UIComponent> parent);

};

