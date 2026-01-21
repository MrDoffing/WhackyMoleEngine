#pragma once
#include "UIComponent.h"

// Widgets
#include "UIGroup.h"

class UIChallengeMode_Rules : public UIComponent
{
private:

	std::shared_ptr<UIGroup> m_group;

	// UI settings
	const Color m_blockBackgroundColor = Color(0x2E222F, 1.0f);
	const Color m_generalTextColor = Color(0x7F708A, 1.0f);
	const Color m_hightlightTextColor = Color(0xFFFFFF, 1.0f);

	const Color m_backgroundOutlineColor = Color(0x3D3445, 1.0f);

private:
	void draw(const D2D1::Matrix3x2F& transform) override {};

public:

	void updateInteraction(float dt);

	UIChallengeMode_Rules(UIPosition position = UIPosition());

};