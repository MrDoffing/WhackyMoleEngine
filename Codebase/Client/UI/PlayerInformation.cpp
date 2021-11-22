#include "pch.h"
#include "PlayerInformation.h"

void PlayerInformation::updateBackground()
{
	// Player
	float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth + this->m_offset;
	float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom;
	float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;
	float height = this->m_BlockHeight;

	this->m_playerName.background = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerName.background.right + this->m_offset;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	this->m_playerInventory.background = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerInventory.background.right + this->m_offset;

	this->m_playerDeposit.background = this->calculatePosition(left, bottom, width, height);

	// Enemy
	left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth + this->m_offset;
	bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;

	this->m_enemyName.background = this->calculatePosition(left, bottom, width, height);

	left = this->m_enemyName.background.right + this->m_offset;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	this->m_enemyInventory.background = this->calculatePosition(left, bottom, width, height);

	left = this->m_enemyInventory.background.right + this->m_offset;

	this->m_enemyDeposit.background = this->calculatePosition(left, bottom, width, height);
}

void PlayerInformation::updateBars()
{
	// Player bottom bar
	float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth + this->m_offset;
	float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom;
	float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;
	float height = this->m_barHeight;

	this->m_playerName.bottomBar = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerName.bottomBar.right + this->m_offset;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	this->m_playerInventory.bottomBar = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerInventory.bottomBar.right + this->m_offset;

	this->m_playerDeposit.bottomBar = this->calculatePosition(left, bottom, width, height);

	// Player top bar
	left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth + this->m_offset;
	bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight + this->m_barHeight;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;

	this->m_playerName.topBar = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerName.topBar.right + this->m_offset;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	this->m_playerInventory.topBar = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerInventory.topBar.right + this->m_offset;

	this->m_playerDeposit.topBar = this->calculatePosition(left, bottom, width, height);

	// Enemy bottom bar
	left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth + this->m_offset;
	bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;

	this->m_enemyName.bottomBar = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerName.bottomBar.right + this->m_offset;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	this->m_enemyInventory.bottomBar = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerInventory.bottomBar.right + this->m_offset;

	this->m_enemyDeposit.bottomBar = this->calculatePosition(left, bottom, width, height);

	// Enemy top bar
	left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth + this->m_offset;
	bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * 2.0f + this->m_barHeight;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;

	this->m_enemyName.topBar = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerName.topBar.right + this->m_offset;
	width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	this->m_enemyInventory.topBar = this->calculatePosition(left, bottom, width, height);

	left = this->m_playerInventory.topBar.right + this->m_offset;

	this->m_enemyDeposit.topBar = this->calculatePosition(left, bottom, width, height);
}

void PlayerInformation::updateTextAndColor()
{
	//Player
	float left = this->m_gridPosition.getAbsolutePosition().m_left;
	float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom;
	float width = this->m_BlockWidth;
	float height = this->m_BlockHeight;

	this->m_playerColorItem = this->calculatePosition(left, bottom, width, height);

	this->m_playerName.item.setAbsolutePosition(this->m_playerName.background);
	this->m_playerInventory.item.setAbsolutePosition(this->m_playerInventory.background);
	this->m_playerDeposit.item.setAbsolutePosition(this->m_playerDeposit.background);

	//Enemy
	bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight;

	this->m_enemyColorItem = this->calculatePosition(left, bottom, width, height);

	this->m_enemyName.item.setAbsolutePosition(this->m_enemyName.background);
	this->m_enemyInventory.item.setAbsolutePosition(this->m_enemyInventory.background);
	this->m_enemyDeposit.item.setAbsolutePosition(this->m_enemyDeposit.background);
}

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
	this->drawBackground();
	this->drawBars();
	this->drawTextAndColor();
	//TODO: create and draw icons
}

void PlayerInformation::drawBackground()
{
	this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
	//Player
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.background, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.background, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.background, m_brush.Get());
	//Enemy
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyName.background, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyInventory.background, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyDeposit.background, m_brush.Get());
}

void PlayerInformation::drawBars()
{
	this->setBrush(m_barColor.m_color, m_barColor.m_opacity);
	//Player
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.bottomBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.bottomBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.bottomBar, m_brush.Get());

	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.topBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.topBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.topBar, m_brush.Get());
	//Enemy
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyName.bottomBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyInventory.bottomBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyDeposit.bottomBar, m_brush.Get());

	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyName.topBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyInventory.topBar, m_brush.Get());
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyDeposit.topBar, m_brush.Get());
}

void PlayerInformation::drawTextAndColor()
{
	//Player
	this->setBrush(m_playerColor.m_color, m_playerColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerColorItem, m_brush.Get());

	this->m_playerName.item.draw();
	this->m_playerInventory.item.draw();
	this->m_playerDeposit.item.draw();

	//Enemy
	this->setBrush(m_enemyColor.m_color, m_enemyColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyColorItem, m_brush.Get());

	this->m_enemyName.item.draw();
	this->m_enemyInventory.item.draw();
	this->m_enemyDeposit.item.draw();
}

PlayerInformation::PlayerInformation(GridPosition position) noexcept
{
	this->m_gridPosition = position;

	this->m_backgroundColor.m_color = 0x2e222f;
	this->m_backgroundColor.m_opacity = 0.5f;

	this->m_barColor.m_color = 0xffffff;
	this->m_barColor.m_opacity = 1.0f;

	this->m_playerColor.m_color = 0xfbb954;
	this->m_playerColor.m_opacity = 1.0f;

	this->m_enemyColor.m_color = 0x905ea9;
	this->m_enemyColor.m_opacity = 1.0f;
	
	this->updateBackground();
	this->updateBars();
	this->updateTextAndColor();
	//// Player background
	//float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth + this->m_offset;
	//float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom;
	//float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.5f;
	//float height = this->m_BlockHeight;

	//// Player bars
	//this->m_playerName.bottomBar = this->calculatePosition(left, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.5f, this->m_barHeight);
	//this->m_playerInventory.bottomBar = this->calculatePosition(this->m_playerName.background.right + this->m_offset, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.25f, this->m_barHeight);
	//this->m_playerDeposit.bottomBar = this->calculatePosition(this->m_playerInventory.background.right + this->m_offset, bottom, this->m_gridPosition.getAbsolutePosition().m_width * 0.25f, this->m_barHeight);	
	
	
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
