#pragma once
#include "Widgets/UIComponent.h"
#include "Widgets/Text.h"
#include "Widgets/SVGLoader.h"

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
	D2D1_RECT_F m_playerColor;
	column m_playerName;
	column m_playerInventory;
	column m_playerDeposit;


	// Enemy information
	bool m_renderEnemyInformation;
	D2D1_RECT_F m_enemyColor;
	column m_enemyName;
	column m_enemyInventory;
	column m_enemyDeposit;

	// Icons
	SVGLoader m_inventoryIcon;
	SVGLoader m_depositIcon;

	// Object creation logic
	float m_fontSize;
	float m_offset;
	float m_barSize;

	void scale() override;
	void update() override;
	void draw() override;
public:
	PlayerInformation(GridPosition position) noexcept;
	virtual ~PlayerInformation() = default;

	void updatePlayerInformation(std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount);
	void updateEnemyInformation(std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount);
};