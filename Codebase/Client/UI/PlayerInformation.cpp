#include "pch.h"
#include "PlayerInformation.h"

D2D1_RECT_F PlayerInformation::calculatePosition(float left, float bottom, float width, float height)
{
	return D2D1::RectF(left, (bottom - height), (left + width), bottom);
}

void PlayerInformation::scale()
{
}

void PlayerInformation::update()
{
}

void PlayerInformation::draw()
{
	// Draw background
	this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.background, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.background, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.background, m_brush.Get());

	// Draw bars
	this->setBrush(m_barColor.m_color, m_barColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.bottomBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.bottomBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.bottomBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.topBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.topBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.topBar, m_brush.Get());

	// Draw color

	// Draw text
}

PlayerInformation::PlayerInformation(GridPosition position) noexcept
{
	this->m_gridPosition = position;

	this->m_backgroundColor.m_color = 0x2e222f;
	this->m_backgroundColor.m_opacity = 0.5f;

	this->m_barColor.m_color = 0xffffff;
	this->m_barColor.m_opacity = 1.0f;
	
	// Player background
	float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth + this->m_offset;
	float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom;

	this->m_playerName.background = this->calculatePosition(left, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.5f, this->m_BlockHeight);
	this->m_playerInventory.background = this->calculatePosition(this->m_playerName.background.right + this->m_offset, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.25f, this->m_BlockHeight);
	this->m_playerDeposit.background = this->calculatePosition(this->m_playerInventory.background.right + this->m_offset, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.25f, this->m_BlockHeight);

	// Player bars
	this->m_playerName.bottomBar = this->calculatePosition(left, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.5f, this->m_barHeight);
	this->m_playerInventory.bottomBar = this->calculatePosition(this->m_playerName.background.right + this->m_offset, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.25f, this->m_barHeight);
	this->m_playerDeposit.bottomBar = this->calculatePosition(this->m_playerInventory.background.right + this->m_offset, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.25f, this->m_barHeight);

	this->m_playerName.topBar = this->calculatePosition(left, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.5f, this->m_barHeight);
	this->m_playerInventory.topBar = this->calculatePosition(this->m_playerName.background.right + this->m_offset, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.25f, this->m_barHeight);
	this->m_playerDeposit.topBar = this->calculatePosition(this->m_playerInventory.background.right + this->m_offset, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.25f, this->m_barHeight);
	
	// Player color and text


	// Enemy background
	// Enemy bars
	// Enemy color and text

	// TODO:
	// Place out everything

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
