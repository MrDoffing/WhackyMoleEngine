#pragma once
#include "UIComponent.h"

// May or may not be used depending on how scaling would work.
enum SCREEN_CATEGORY
{
	SMALL,		// screen.x <= 720px
	MEDIUM,		// screen.x > 720px && screen.x < 2560px	// example: 1920px
	LARGE		// screen.x => 2560px
};

// A gridsystem has to be fluid and work with any screen size.
// Therefore everything will be defined in percentages.
// The only reason the grid system is a UIComponent is because it is nice to be able to render it to see where everything would be.
class GridSystem : public UIComponent
{
private:
public:
	GridSystem() noexcept;
	virtual ~GridSystem() = default;

	void update() override;
	void render() override;
};

enum UNIT_X
{

};

enum UNIT_Y
{

};
