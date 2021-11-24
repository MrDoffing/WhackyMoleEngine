#pragma once
#include "UIComponent.h"
#include "Button.h"

class Input : public UIComponent 
{
private:
	std::wstring m_label;
	bool m_typing;
	std::wstring m_savedInput;
	std::wstring m_displayedInput;
	Button m_saveButton;

	void scale() override;
	void draw() override;
	void update() override;

	void processInput();
public:
	Input(GridPosition = GridPosition(), std::wstring label = L"input") noexcept;
	virtual ~Input() = default;

	bool checkMouseClick();
};