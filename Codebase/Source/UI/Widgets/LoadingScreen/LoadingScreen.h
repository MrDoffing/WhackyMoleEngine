#pragma once
#include "_UIWidgets.h"

class LoadingScreen : public UIComponent {
private:
	std::shared_ptr<UIGroup> m_root;

	std::shared_ptr<UIRectangle> m_background;
	const float2 m_textBoxSize = float2(1000.0f, 100.0f);
	const float2 m_iconSize = float2(80.0f, 80.0f);
	const float m_fontSize = 40.0f;
	const float m_textOffset = 100.0f;
	const float2 m_iconOffset = float2(150.0f, 50.0f);
	const float2 m_pickaxeOffset = float2(-80.0f, -90.0f);
	const float2 m_mineralOffset = float2(-10.0f, -80.0f);
	const float2 m_loadingBarSize = float2(1500.0f, 50.0f);
	std::shared_ptr<UIRectangle> m_loadingBar;
	std::shared_ptr<UIRectangle> m_loaded;
	float m_loadingPercentage = 0.1f;

	std::shared_ptr<TextFormat> m_textFormat;
	std::shared_ptr<Text> m_tipsText;
	std::shared_ptr<SVGLoader> m_svg_pickaxe;
	std::shared_ptr<SVGLoader> m_svg_mineral;
	std::vector<std::wstring> m_tipsLibrary;

	enum TipsState {
		Tips_FadeIn,
		Tips_Visible,
		Tips_FadeOut,
		Tips_Hidden
	} 
	m_tipsState = Tips_FadeIn; // specifies state of tip

	float m_tipsTimer = 0;
	const float m_tipsFadeTime = 1.f; // time in seconds the tip fade
	const float m_tipsHiddenTime = 0.5f; // time in seconds the tip is invisible
	const float m_tipsFadeOffset = 20; // number of pixels the tip moves on fade animation
	const float m_animationLoop = 0.5f;
	const float m_pickaxeAnimationSpeed = 1.0f;
	float m_tipsOpacity = 0;
	float m_tipsOffset = 0;
	float m_tipsAnim = 0;
	float m_loadingScreenAnimationTimer = 0;

	void refreshUI() override;
public:
	LoadingScreen() noexcept;
	virtual ~LoadingScreen() = default;
	void update(float dt);
	void setLoadingPercentage(float percentage);
};

