#include "pch.h"
#include "UIGroup.h"

void UIGroup::scale()
{
}

void UIGroup::update()
{
}

void UIGroup::draw(const D2D1::Matrix3x2F& transform)
{
}

std::shared_ptr<UIGroup> UIGroup::Create(std::shared_ptr<UIComponent> parent) {
	std::shared_ptr<UIGroup> group = std::make_shared<UIGroup>();
	if (parent != nullptr)
		parent->addChild(group);
	return group;
}