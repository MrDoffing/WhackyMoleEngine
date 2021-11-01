#pragma once

#include "UIComponent.h"
#include "Text.h"

// This is the checkbox class, it renders and manages the interaction with the checkbox.
// It is fully customisable.
class Checkbox : public UIComponent
{
private:
	// Base objects
	std::unique_ptr<Text> m_text;
	D2D1_ROUNDED_RECT m_checkBoxPosition;
	float m_textDistance;
	float m_currentTextDistance;
	float m_checkBoxWidth;
	float m_checkBoxHeight;
	bool m_eventHappened;
	bool m_checked;
	bool m_hovering;

	// Checked object
	Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> m_gradientBrush;
	Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> m_gradientStops;

	Microsoft::WRL::ComPtr<ID2D1GeometrySink> m_sink;

	Microsoft::WRL::ComPtr<ID2D1PathGeometry> m_checkGeometry;

	// Colors
	std::unique_ptr<WidgetColor> m_checkBoxColor;
	Color m_textColor;

	bool setGradientProperties();
	void createGradientBrush();
	void createCheckObject();
public:
	Checkbox(GridPosition position, std::shared_ptr<TextFormat> format, std::wstring text = L"Text holder", float textDistanceTocheckBox = 200.0f) noexcept;
	virtual ~Checkbox() = default;

	bool checkMouseHover();
	bool checkMouseClick();
	bool checkIfMouseChecked();
	bool checkIfMouseUnchecked();

	void changeText(std::wstring text);
	void changeCheckBoxColor(Color baseColor, Color hoverColor, Color clickColor);
	void changeTextColor(Color baseColor);
	void changeCheckedStatus(bool status);

	D2D1_RECT_F getPosition() const;

	void scale() override;
	void update() override;
	void render() override;
};

