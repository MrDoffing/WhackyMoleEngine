#pragma once


class TimeLimitUI : public UIComponent {
private:
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_UIRoot;

	//The visuals
	std::shared_ptr<UIRectangle> m_background;

	std::shared_ptr<Text> m_timeText;
	std::shared_ptr<Text> m_timeLimitText;

	std::shared_ptr<SVGLoader> m_clockIcon;
	std::shared_ptr<SVGLoader> m_timeLimitIcon;

	//The logic
	int m_timeIntervalCounter = 7;

	//edit variables
	const float m_textPadding = 10.0f;
	const float m_screenPaddingTop = 55.0f; //DONE
	const float2 m_backgroundSize = float2(420.0f, 60.0f);

	const float m_iconPadding = 10.0f;
	const float2 m_iconSize = float2(79.6f,103.3f);

	const float m_fontSize = 54.0f;

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override {}
public:
	TimeLimitUI() noexcept;
	virtual ~TimeLimitUI() = default;

	void calculateTimeLimit(int seconds);
};

