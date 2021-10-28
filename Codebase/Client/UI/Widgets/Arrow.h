#pragma once
#include "UIComponent.h"

class Arrow : public UIComponent
{
private:
	Color m_color;

	//Private functions for updating with the screen size
	void scale() override;
	void update() override;
public:
	Arrow() noexcept;
	virtual ~Arrow() = default;

	void setOpacity(float alpha);
	void setPosition(float x, float y);
	void setRotation(float rotation);
	void setScale(float percentage);


	void render() override;
};