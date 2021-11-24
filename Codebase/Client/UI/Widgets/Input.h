#pragma once
#include "UIComponent.h"
#include "Button.h"
#include "PlainSquare.h"

class Input : public UIComponent 
{
private:
	PlainSquare m_inputField;
	Button m_saveButton;
	Text m_input;

	std::wstring m_label;
	bool m_typing;
	std::wstring m_savedInput;
	std::wstring m_displayedInput;

	void scale() override;
	void draw() override;
	void update() override;

	void processInput();
public:
	Input(GridPosition position = GridPosition(), std::wstring label = L"input") noexcept;
	virtual ~Input() = default;

	bool checkInput(float dt);
};