#include "pch.h"
#include "PlayerInformation.h"

void PlayerInformation::scale()
{
}

void PlayerInformation::update()
{
}

void PlayerInformation::draw()
{
}

PlayerInformation::PlayerInformation(GridPosition position) noexcept
{
	this->m_gridPosition = position;

	// Figure out how to use position to place out the backgrounds
	// Place out the bars
	// Place out the text and set the text format

}

void PlayerInformation::updatePlayerInformation(std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount)
{
	this->m_playerName.item.setText(name);
	this->m_playerInventory.item.setText(inventoryAmount);
	this->m_playerDeposit.item.setText(depositAmount);
}

void PlayerInformation::updateEnemyInformation(std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount)
{
	this->m_enemyName.item.setText(name);
	this->m_enemyInventory.item.setText(inventoryAmount);
	this->m_enemyDeposit.item.setText(depositAmount);
}
