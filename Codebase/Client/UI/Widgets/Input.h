#pragma once
#include "UIComponent.h"
#include "Button.h"

class Input : public UIComponent 
{
private:
	bool m_typing;
	std::wstring m_savedInput;
	std::wstring m_displayedInput;
	Button m_saveButton;

	void scale() override;
	void draw() override;
	void update() override;
public:
	Input() noexcept;
	virtual ~Input() = default;
};