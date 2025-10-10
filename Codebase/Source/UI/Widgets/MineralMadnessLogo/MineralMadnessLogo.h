#pragma once
#include "_UIWidgets.h"

//TODO: add logo for the different languages
class MineralMadnessLogo : public UIComponent {
private:
	std::shared_ptr<UIGroup> m_root;

	const float m_logoPadding = 180.0f;
	const float2 m_logoSize = float2(836.0f, 300.0f);
	const float2 m_fuseSize = float2(44.0f, 44.0f);
	const float2 m_sparkleSize = float2(51.0f, 51.0f);

	const float m_animationLoop = 2.f;
	const float m_animationSpeed = 1.0f;
	double m_startTimer = 0.0;
	const double m_zoomDuration = 1.0;
	bool m_mainMenuPosition = false; //true = main menu, false = anywhere else

	std::shared_ptr<SVGLoader> m_mineralMadness;
	std::shared_ptr<SVGLoader> m_fuse;
	std::shared_ptr<SVGLoader> m_sparkleBomb;
	std::shared_ptr<SVGLoader> m_sparkleM;
	std::shared_ptr<SVGLoader> m_sparkleE;
	float m_titleAnimationTimer = 0;
	void refreshUI() override;
public:
	MineralMadnessLogo() noexcept;
	virtual ~MineralMadnessLogo() = default;
	void update(float dt);
	void updateTitleZoomIn(float dt);
	bool isZoomAnimationFinished() const;
	void setLocalScale(float scale);
	void toggleMainMenuPosition(bool position);
};