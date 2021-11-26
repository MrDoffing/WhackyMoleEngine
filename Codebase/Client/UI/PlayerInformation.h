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

	struct row
	{
		int entryIndex;
		D2D1_RECT_F colorItem;
		column name;
		column inventory;
		column deposit;
		Color color;
	};

	// Scoreboard information
	std::vector<row> m_scoreBoardInfo;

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

	// Player index
	int m_playerIndex = 0;

	// Inventory change
	Text m_pickUpText;
	float m_pickUpTimer = 0.0f;
	float m_pickUpTimer2 = 0.0f;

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
	void updateEnemyInformation(int entryIndex, std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color);
	
	void createNewEntry(int entryIndex, std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color);
	void clearEntries();

	void inventoryChange(int change, float timer);
	void updatePickUpText(double dt);
};