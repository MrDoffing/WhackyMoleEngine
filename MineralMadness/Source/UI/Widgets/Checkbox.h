#pragma once
#include "UIComponent.h"
class Checkbox : public UIComponent
{
private:

	bool checkMousePosition();
	void onEvent(const Event* e) override;
public:
	Checkbox() noexcept;
	virtual ~Checkbox() = default;

	void update() override;
	void render() override;
};

