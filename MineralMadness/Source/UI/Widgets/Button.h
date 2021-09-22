#pragma once
#include "UIComponent.h"
#include "Text.h"

// This is the button UI class, It purpose is the handle interaction 
// whenever the player wants to interact with something on screen.
// The button is fully customizable to be any color and size.
class Button : public UIComponent 
{
private:
	Text m_text;
	UINT32 m_boxHoverColor;
	float m_boxHoverOpacity;

	UINT32 m_boxColor;
	float m_boxOpacity;
	float m_textPadding;
	D2D1_RECT_F m_buttonPosition;

	bool checkMousePosition();
	void onEvent(const Event* e) override;
public:
	Button() noexcept;
	Button(D2D1_RECT_F buttonPosition, std::wstring text = L"Text holder", UINT32 hexColor = 0xffffff, float opacity = 0.5f, float textPadding = 10.0f) noexcept;
	virtual ~Button() = default;

	void changeTextFormat(IDWriteTextFormat* format);
	void changeTextColor(UINT32 hexColor, float opacity);
	void ChangeText(std::wstring text);
	D2D1_RECT_F getInteractBox() const;
	void update() override;
	void render() override;
};

