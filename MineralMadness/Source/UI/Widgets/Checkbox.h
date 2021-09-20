#pragma once

#include "UIComponent.h"
#include "Text.h"

class Checkbox : public UIComponent
{
private:
	std::unique_ptr<Text> m_text;
	bool m_checked;
	UINT32 m_checkBoxColor;
	float m_checkBoxOpacity;

	UINT32 m_filledBoxColor;
	float m_filledBoxOpacity;

	float m_textPadding;
	D2D1_RECT_F m_interactBox;

	bool checkMousePosition();
	void onEvent(const Event* e) override;
public:
	Checkbox(D2D1_RECT_F boxPosition, std::wstring text = L"Text holder", UINT32 checkHexColor = 0xffffff, float checkOpacity = 0.5f, float textPadding = 10.0f) noexcept;
	virtual ~Checkbox() = default;

	void update() override;
	void render() override;
};

