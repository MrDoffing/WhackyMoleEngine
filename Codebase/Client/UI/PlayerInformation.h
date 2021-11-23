#pragma once
#include "Widgets/UIComponent.h"
#include "Widgets/Text.h"
#include "Widgets/SVGLoader.h"
#include "Widgets/PlainSquare.h"

class PlayerInformation : public UIComponent
{
private:
	struct column
	{
		Text item;
		D2D1_RECT_F topBar;
		D2D1_RECT_F background;
		D2D1_RECT_F bottomBar;
	};

	// Player information
	D2D1_RECT_F m_playerColorItem;
	column m_playerName;
	column m_playerInventory;
	column m_playerDeposit;


	// Enemy information
	bool m_renderEnemyInformation;
	D2D1_RECT_F m_enemyColorItem;
	column m_enemyName;
	column m_enemyInventory;
	column m_enemyDeposit;

	// Icons
	SVGLoader m_playerIcon;
	SVGLoader m_enemyIcon;
	SVGLoader m_inventoryIcon;
	SVGLoader m_depositIcon;

	// Object creation logic
	float m_offset = 5.0f;
	float m_padding = 10.0f;
	float m_barHeight = 5.0f;
	float m_BlockHeight = 50.0f;
	float m_BlockWidth = 20.0f;
	float m_iconSize = 50.0f;

	// Color
	Color m_barColor;
	Color m_backgroundColor;
	Color m_playerColor;
	Color m_enemyColor;

	D2D1_RECT_F calculatePosition(float left, float bottom, float width, float height);
	void scale() override;

	void update() override;
	void updateBackground();
	void updateBars();
	void updateTextAndColor();
	void updateSVG();

	void draw() override;
	void drawBackground();
	void drawBars();
	void drawTextAndColor();
	void drawSVG();

	void setSubWidgets(D2D1::Matrix3x2F matrix, MATRIX_TYPE type) override;
public:
	PlayerInformation(GridPosition position) noexcept;
	virtual ~PlayerInformation() = default;

	void updatePlayerInformation(std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color);
	void updateEnemyInformation(std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color);
};