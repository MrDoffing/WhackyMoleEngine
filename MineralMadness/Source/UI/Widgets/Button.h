#pragma once
#include "UIComponent.h"
#include "Text.h"


class Button : public UIComponent {
private:
	D2D1_RECT_F m_interactBox;
	float m_textPadding;
public:
	Button() noexcept;
	virtual ~Button() = default;

	void setText(std::wstring text);
	D2D1_RECT_F getInteractBox() const;
	void update();
	void render();
};

