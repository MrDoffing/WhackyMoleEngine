#pragma once
#include "UIComponent.h"

class DepositIcon : public UIComponent
{
private:
	Color m_color;

	void scale() override;
	void update() override;
public:
	DepositIcon() noexcept;
	virtual ~DepositIcon() = default;

	void setOpacity(float alpha);
	void setPosition(float x, float y);
	void setRotation(float rotation);
	void setScale(float percentage);

	void render() override;
};
