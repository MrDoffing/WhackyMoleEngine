#pragma once
#include "Text.h"
#include "UIComponent.h"

//This will be used later for when we want to combine two widgets and put them next to eachother (in this case, and icon and text)
// It will be used in the controler state and the HUD later when it is done, for now it doesn't do anything.
class IconText : public UIComponent
{
private:
	float m_distance;

	void scale() override;
	void update() override;
public:
	IconText(GridPosition position = GridPosition(), std::shared_ptr<TextFormat> format = std::make_shared<TextFormat>()) noexcept;
	virtual ~IconText() = default;

	void flipIconAndTextPosition();
	void setDistanceBetweenIconText(float distance);

	void render() override;
};