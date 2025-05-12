#pragma once
#include "UIComponent.h"
#include "Text.h"
#include "SVGLoader.h"
#include "PlainSquare.h"
#include "NetworkUtility.h"

class PlayerInformation2 : public UIComponent
{

};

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
		ClientID id;
		int entryIndex;
		D2D1_RECT_F colorItem;
		column name;
		column inventory;
		column deposit;
		column ping;
		Color color;
		SVGLoader victoryIcon;
	};

	// Scoreboard information
	std::vector<row> m_scoreBoardInfo;

	// Icons
	SVGLoader m_playerIcon;
	SVGLoader m_enemyIcon;
	SVGLoader m_inventoryIcon;
	SVGLoader m_depositIcon;
	SVGLoader m_pingIcon;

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

	// Match info
	int m_playerIndex = 0;
	int m_localInventory = 0;

	// Inventory change
	Text m_pickUpText;
	float m_pickUpTimer = 0.0f;
	float m_pickUpTimer2 = 0.0f;
	int m_pickUpChange = 0;

	// Flag animation
	float m_animationTimer = 0.0f;

	D2D1_RECT_F calculatePosition(float left, float bottom, float width, float height);
	void scale() override;

	void update() override;
	void updateBackground();
	void updateBars();
	void updateTextAndColor();
	void updateSVG();

	void draw(const D2D1::Matrix3x2F& transform) override;
	void drawBackground(const D2D1::Matrix3x2F& transform);
	void drawBars(const D2D1::Matrix3x2F& transform);
	void drawTextAndColor(const D2D1::Matrix3x2F& transform);
	void drawSVG(const D2D1::Matrix3x2F& transform);

	//void setSubWidgets(D2D1::Matrix3x2F matrix, MATRIX_TYPE type) override;
public:
	PlayerInformation(GridPosition position) noexcept;
	virtual ~PlayerInformation() = default;

	void updateLeaderboard(ClientID id, int entryIndex, std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color, int ping);
	
	void createNewEntry(ClientID id, int entryIndex, std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color, int ping);
	void clearEntries();

	void inventoryChange(int change, float timer);
	void update(double dt);

	int getSize() const;
};