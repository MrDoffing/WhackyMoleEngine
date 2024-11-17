#pragma once
#include "UIComponent.h"
#include "UIRectangle.h"
#include "Text.h"

class DigitInput : public UIComponent {
private:
	class Digit : public UIComponent {
	private:
		int m_value = 0;
		std::shared_ptr<UIRectangle> m_background;
		std::shared_ptr<Text> m_text;
	public:
		std::shared_ptr<UIRectangle> getBackground() const {
			return m_background;
		}
		std::shared_ptr<Text> getText() const {
			return m_text;
		}
		void onRectChange(const D2D1_RECT_F& rect) override {
			m_background->setGridPosition(rect);
			m_text->setGridPosition(rect);
		}

		void setValue(int value) {
			m_value = value;
			m_text->setText(std::to_wstring(value));
		}
		int getValue() const {
			return m_value;
		}

		Digit(GridPosition position, std::shared_ptr<TextFormat> textFormat) {
			m_background = std::make_shared<UIRectangle>(GridPosition());
			m_text = std::make_shared<Text>(GridPosition(), textFormat, L"");
			setValue(m_value);
			setGridPosition(position);
			UINode::addChild(m_background);
			UINode::addChild(m_text);
		}
	};
	size_t m_digitCount;
	std::vector<std::shared_ptr<Digit>> m_digits;

	const float m_height;
	const float WIDTH_RATIO = 0.75f; // width per height ratio
	const float DIGIT_PADDING_FACTOR = 0.4f; // padding percentile of width
	const float DIGIT_BACKGROUND_ROUNDING_FACTOR = 0.5f; // background roundess (1 = circle, 0 = square)
	const float TEXT_SIZE_FACTOR = 0.75f;

	D2D1_RECT_F m_digitRect;

	// Selection Anim
	int m_selectedDigit = -1;
	float m_flashTimer = 0.f;
	const float m_flashDuration = 0.2f; // in seconds

private:
	void draw(const D2D1::Matrix3x2F& transform) override;
	void onRectChange(const D2D1_RECT_F& rect) override;

	void setSelection(int selection);

public:
	int getInput() const;
	void updateInteraction(double dt);

	DigitInput(size_t digitCount, float height = 50.f);
};