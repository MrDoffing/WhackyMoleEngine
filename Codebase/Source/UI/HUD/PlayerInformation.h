#pragma once

class PlayerInformation : public UIComponent 
{
private:
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_UIRoot;

	ExplosionToolType m_leftSecondHand;
	MeleeToolType m_leftFirstHand;
	MovementToolType m_rightHand;

	std::shared_ptr<SVGLoader> m_background;
	std::shared_ptr<SVGLoader> m_movementIcon;
	std::shared_ptr<SVGLoader> m_meeleIcon;
	std::shared_ptr<SVGLoader> m_explosionIcon;


	void renderGrappleCharges();

	void iconSelection();

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	PlayerInformation() noexcept;
	virtual ~PlayerInformation() = default;

	void setMovementTool(MovementToolType tool);
	void setMeeleTool(MeleeToolType tool);
	void setExplosionTool(ExplosionToolType tool);
};