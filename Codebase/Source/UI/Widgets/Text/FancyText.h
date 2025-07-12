#pragma once
#include "UIComponent.h"

/*
A slightly fancy version of the text class, mainly made for the VICTORY and the DEFEAT text, 
but can propably be used for headers as well.
*/

enum textStyle
{
	Victory,
	Defeat
};

class FancyText : public UIComponent {
private:
public:
	FancyText() noexcept;
	virtual ~FancyText() = default;
};

