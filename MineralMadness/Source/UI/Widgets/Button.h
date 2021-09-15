#pragma once
#include "UIComponent.h"
#include "Text.h"


class Button : public UIComponent {
private:
	Microsoft::WRL::ComPtr<Event> m_clickEvent;
	Microsoft::WRL::ComPtr<Text> m_text;
	UINT32 m_boxHoverColor;
	float m_boxHoverOpacity;

	UINT32 m_boxColor;
	float m_boxOpacity;
	float m_textPadding;
	D2D1_RECT_F m_interactBox;

	bool checkMousePosition();
	void onEvent(const Event* e) override;
public:
	Button(D2D1_RECT_F buttonPosition, std::wstring text = L"Text holder", UINT32 hexColor = 0xffffff, float opacity = 0.5f, float textPadding = 10.0f) noexcept;
	virtual ~Button() = default;

	void setText(std::wstring text);
	D2D1_RECT_F getInteractBox() const;
	void update();
	void render();
};

