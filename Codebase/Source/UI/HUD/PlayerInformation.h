#pragma once

class PlayerInformation : public UIComponent
{
private:
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_UIRoot;

	ExplosionToolType m_explosionTool;
	MeleeToolType m_meleeTool;
	MovementToolType m_MovementTool;

	std::shared_ptr<SVGLoader> m_background;
	std::shared_ptr<SVGLoader> m_backgroundLeftSecond;
	//std::shared_ptr<SVGLoader> m_backgroundRightCooldown; later?
	std::shared_ptr<SVGLoader> m_movementIcon;
	std::shared_ptr<SVGLoader> m_meeleIcon;
	std::shared_ptr<SVGLoader> m_meeleMiniIcon;
	std::shared_ptr<SVGLoader> m_explosionIcon;
	std::shared_ptr<SVGLoader> m_explosionMiniIcon;

	const float2 m_backgroundSize = float2(488.6f, 177.3f);
	const float2 m_miniBackgroundSize = float2(86.6f, 86.0f);

	const float2 m_iconSize = float2(83.0f, 83.0f);
	const float2 m_miniIconSize = float2(45.0f, 45.0f);

	const float m_miniBackgroundPadding = 160.0f;
	const float m_screenPaddingBottom = 38.0f;
	const float m_miniIconPaddingBottom = 25.0f;
	const float m_miniIconPaddingRight = 100.0f;
	const float m_IconPaddingBottom = 35.0;
	const float m_IconCenterOffset = 80.0;

	//Bomb only UI
	std::shared_ptr<Text> m_bombFuseText;
	std::shared_ptr<SVGLoader> m_bombExplosion;
	float m_detonationCountDown;
	bool m_ignited;
	float m_explosionAnimationTimer = 1.0f;

	const float m_fontSize = 64.0f;
	const float m_textPadding = 40.0f;
	const float2 m_bombExplosionIconOffset = float2(75.0f,20.0f);
	const float2 m_bombExplosionSize = float2(103.7f, 138.0f);

	void renderGrappleCharges();
	void renderBombUI(double dt);
	void onEvent(const Event* e);

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	PlayerInformation() noexcept;
	virtual ~PlayerInformation() = default;

	void weaponSwitch();

	void setMovementTool(MovementToolType tool);
	void setMeeleTool(MeleeToolType tool);
	void setExplosionTool(ExplosionToolType tool);
	void updatePlayerInformation(double dt);
};