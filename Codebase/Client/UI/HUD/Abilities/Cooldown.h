#pragma once
#include "UIComponent.h"
#include "SVGLoader.h"

class Cooldown : public UIComponent {
private:
	std::vector<D2D1_RECT_F> m_charges;
	D2D1_RECT_F m_position;
	D2D1_RECT_F m_cooldown;
	SVGLoader m_icon;

	int m_chargesLeft;
	float m_chargeDistance;
	float m_outlineSize;
	float m_cooldownSize;

	Color m_backgroundColor;
	Color m_cooldownColor;
	Color m_chargeColor;
	Color m_outlineColor;
	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
	void drawFeedback(const D2D1::Matrix3x2F& transform);
	//void setSubWidgets(D2D1::Matrix3x2F matrix, MATRIX_TYPE type);
public:
	Cooldown(GridPosition position = GridPosition(), std::wstring svgFile = L"bomb.svg") noexcept;
	virtual ~Cooldown() = default;

	void setChargeAmount(int amount);

	//void render();

	void updateChargeFeedback(int amount);
	void updateCooldown(float percentage);

	void setWidgetColor(UINT32 color);
	void setCooldownColor(UINT32 color);
	void setOutlineColor(UINT32 color);
	void setIcon(std::wstring fileName);
};