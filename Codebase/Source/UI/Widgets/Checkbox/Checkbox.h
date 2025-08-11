#pragma once
#include "UIComponent.h"
#include "Text.h"
#include "Sound.h"

// This is the checkbox class, it renders and manages the interaction with the checkbox.
// It is fully customisable.
class Checkbox : public UIComponent
{
private:
	// Base objects
	std::unique_ptr<Text> m_text;
	D2D1_ROUNDED_RECT m_checkBoxPosition;
	float m_roundness;
	float m_textDistance;
	float m_currentTextDistance;
	bool m_eventHappened;
	bool m_checked;
	bool m_hovering;

	// Checked object
	Microsoft::WRL::ComPtr<ID2D1GeometrySink> m_sink;
	Microsoft::WRL::ComPtr<ID2D1PathGeometry> m_checkGeometry;

	// Sound
	static std::unique_ptr<Sound> m_checkedSound;
	static std::unique_ptr<Sound> m_uncheckedSound;

	// Colors
	std::unique_ptr<WidgetColor> m_checkBoxColor;
	Color m_checkColor;

	void createCheckObject();

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	Checkbox(GridPosition position, std::shared_ptr<TextFormat> format, std::wstring text = L"Text holder", float textDistanceTocheckBox = 200.0f) noexcept;
	virtual ~Checkbox() = default;

	bool checkMouseHover();
	bool checkMouseClick();
	bool checkIfMouseChecked();
	bool checkIfMouseUnchecked();

	void setText(std::wstring text);
	void setText(std::string text);
	void setCheckBoxColor(Color baseColor, Color hoverColor, Color clickColor);
	void setTextColor(Color baseColor);
	void setCheckedStatus(bool status);

	D2D1_RECT_F getPosition() const;
};

