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
	std::shared_ptr<SVGLoader> m_meleeIcon;
	std::shared_ptr<SVGLoader> m_meleeMiniIcon;
	std::shared_ptr<SVGLoader> m_explosionIcon;
	std::shared_ptr<SVGLoader> m_explosionMiniIcon;

	std::shared_ptr<keyIcon> m_weaponSwitch;
	std::shared_ptr<keyIcon> m_movementAbility;
	std::shared_ptr<keyIcon> m_weaponAbility;
	std::shared_ptr<keyIcon> m_scannerAbility;

	const float2 m_backgroundSize = float2(488.6f, 177.3f);
	const float2 m_miniBackgroundSize = float2(86.6f, 86.0f);

	const float2 m_iconSize = float2(83.0f, 83.0f);
	const float2 m_miniIconSize = float2(45.0f, 45.0f);

	const float2 m_miniBackgroundPadding = float2(-160.f, m_backgroundSize.y / 2);
	const float m_miniIconPaddingBottom = -47.0f;
	const float m_miniIconPaddingRight = 80.0f;
	const float m_IconPaddingBottom = -2.5f;
	const float m_IconCenterOffset = 80.0f + 83.f / 2;

	WeaponSwitchEvent::ActiveTool m_activeTool = WeaponSwitchEvent::ActiveTool::MeleeTool;

	bool m_leftToolVisibility = true;
	bool m_rightToolVisibility = true;
	bool m_miniLeftToolVisibility = true;

	//Detonable
	int m_nrOfDetonablesLeft = 5;

	//Bomb only UI
	std::shared_ptr<Text> m_bombFuseText;
	std::shared_ptr<SVGLoader> m_bombExplosion;
	float m_detonationCountDown;
	bool m_ignited;
	const float m_explosionAnimationDuration = 1.f;
	float m_explosionAnimationTimer = 0.f;

	const float m_fontSize = 54.0f;
	const float m_textPadding = 40.0f;
	const float2 m_bombExplosionSize = float2(103.7f, 138.0f);

	void updateWeaponAbilityKey();
	void renderGrappleCharges();
	void onEvent(const Event* e) override;

	void refreshUI() override;
	void draw(const D2D1::Matrix3x2F& transform) override {}
public:
	PlayerInformation() noexcept;
	virtual ~PlayerInformation() = default;

	void setMovementTool(MovementToolType tool);
	void setMeleeTool(MeleeToolType tool);
	void setExplosionTool(ExplosionToolType tool);
	void updatePlayerInformation(float dt);
};