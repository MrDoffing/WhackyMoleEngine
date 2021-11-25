#include "pch.h"
#include "PlayerInformation.h"

void PlayerInformation::updateBackground()
{
	//// Player
	//float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
	//float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom;
	//float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
	//float height = this->m_BlockHeight;

	//this->m_playerName.background = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerName.background.right + this->m_offset;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	//this->m_playerInventory.background = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerInventory.background.right + this->m_offset;

	//this->m_playerDeposit.background = this->calculatePosition(left, bottom, width, height);

	//// Enemy
	//left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
	//bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;

	//this->m_enemyName.background = this->calculatePosition(left, bottom, width, height);

	//left = this->m_enemyName.background.right + this->m_offset;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	//this->m_enemyInventory.background = this->calculatePosition(left, bottom, width, height);

	//left = this->m_enemyInventory.background.right + this->m_offset;

	//this->m_enemyDeposit.background = this->calculatePosition(left, bottom, width, height);


	for (int i = 0; i < m_scoreBoardInfo.size(); i++)
	{
		float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
		float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * i;
		float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
		float height = this->m_BlockHeight;

		m_scoreBoardInfo.at(i).name.background = this->calculatePosition(left, bottom, width, height);

		left = this->m_scoreBoardInfo.at(i).name.background.right + this->m_offset;
		width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

		m_scoreBoardInfo.at(i).inventory.background = this->calculatePosition(left, bottom, width, height);

		left = this->m_scoreBoardInfo.at(i).inventory.background.right + this->m_offset;

		this->m_scoreBoardInfo.at(i).deposit.background = this->calculatePosition(left, bottom, width, height);
	}
}

void PlayerInformation::updateBars()
{
	//// Player bottom bar
	//float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
	//float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom;
	//float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
	//float height = this->m_barHeight;

	//this->m_playerName.bottomBar = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerName.bottomBar.right + this->m_offset;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	//this->m_playerInventory.bottomBar = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerInventory.bottomBar.right + this->m_offset;

	//this->m_playerDeposit.bottomBar = this->calculatePosition(left, bottom, width, height);

	//// Player top bar
	//left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
	//bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight + this->m_barHeight;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;

	//this->m_playerName.topBar = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerName.topBar.right + this->m_offset;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	//this->m_playerInventory.topBar = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerInventory.topBar.right + this->m_offset;

	//this->m_playerDeposit.topBar = this->calculatePosition(left, bottom, width, height);

	//// Enemy bottom bar
	//left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
	//bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;

	//this->m_enemyName.bottomBar = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerName.bottomBar.right + this->m_offset;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	//this->m_enemyInventory.bottomBar = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerInventory.bottomBar.right + this->m_offset;

	//this->m_enemyDeposit.bottomBar = this->calculatePosition(left, bottom, width, height);

	//// Enemy top bar
	//left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
	//bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * 2.0f + this->m_barHeight;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;

	//this->m_enemyName.topBar = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerName.topBar.right + this->m_offset;
	//width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

	//this->m_enemyInventory.topBar = this->calculatePosition(left, bottom, width, height);

	//left = this->m_playerInventory.topBar.right + this->m_offset;

	//this->m_enemyDeposit.topBar = this->calculatePosition(left, bottom, width, height);

	for (int i = 0; i < m_scoreBoardInfo.size(); i++)
	{
		// Enemy bottom bar
		float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
		float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * i;
		float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
		float height = this->m_barHeight;

		m_scoreBoardInfo.at(i).name.bottomBar = this->calculatePosition(left, bottom, width, height);

		left = m_scoreBoardInfo.at(i).name.bottomBar.right + this->m_offset;
		width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

		
		m_scoreBoardInfo.at(i).inventory.bottomBar = this->calculatePosition(left, bottom, width, height);

		left = m_scoreBoardInfo.at(i).inventory.bottomBar.right + this->m_offset;

		m_scoreBoardInfo.at(i).deposit.bottomBar = this->calculatePosition(left, bottom, width, height);

		// Enemy top bar
		left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
		bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * 2.0f + this->m_barHeight;
		width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;

		m_scoreBoardInfo.at(i).name.topBar = this->calculatePosition(left, bottom, width, height);

		left = m_scoreBoardInfo.at(i).name.topBar.right + this->m_offset;
		width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

		m_scoreBoardInfo.at(i).inventory.topBar = this->calculatePosition(left, bottom, width, height);

		left = m_scoreBoardInfo.at(i).inventory.topBar.right + this->m_offset;

		m_scoreBoardInfo.at(i).deposit.topBar = this->calculatePosition(left, bottom, width, height);
	}
}

void PlayerInformation::updateTextAndColor()
{
	////Player
	float left = this->m_gridPosition.getAbsolutePosition().m_left;
	float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom;
	float width = this->m_BlockWidth;
	float height = this->m_BlockHeight;

	//this->m_playerColorItem = this->calculatePosition(left, bottom, width, height);

	//this->m_playerName.item.setAbsolutePosition(this->m_playerName.background.left, this->m_playerName.background.right, this->m_playerName.background.top + this->m_padding, this->m_playerName.background.bottom - this->m_padding);
	//this->m_playerDeposit.item.setAbsolutePosition(this->m_playerInventory.background.left, this->m_playerInventory.background.right, this->m_playerInventory.background.top + this->m_padding, this->m_playerInventory.background.bottom - this->m_padding);
	//this->m_playerInventory.item.setAbsolutePosition(this->m_playerDeposit.background.left, this->m_playerDeposit.background.right, this->m_playerDeposit.background.top + this->m_padding, this->m_playerDeposit.background.bottom - this->m_padding);

	////Enemy
	//bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight;

	//this->m_enemyColorItem = this->calculatePosition(left, bottom, width, height);

	//this->m_enemyName.item.setAbsolutePosition(this->m_enemyName.background.left, this->m_enemyName.background.right, this->m_enemyName.background.top + this->m_padding, this->m_enemyName.background.bottom - this->m_padding);
	//this->m_enemyDeposit.item.setAbsolutePosition(this->m_enemyInventory.background.left, this->m_enemyInventory.background.right, this->m_enemyInventory.background.top + this->m_padding, this->m_enemyInventory.background.bottom - this->m_padding);
	//this->m_enemyInventory.item.setAbsolutePosition(this->m_enemyDeposit.background.left, this->m_enemyDeposit.background.right, this->m_enemyDeposit.background.top + this->m_padding, this->m_enemyDeposit.background.bottom - this->m_padding);

	for (int i = 0; i < m_scoreBoardInfo.size(); i++)
	{
		bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * i;

		m_scoreBoardInfo.at(i).colorItem = this->calculatePosition(left, bottom, width, height);

		m_scoreBoardInfo.at(i).name.item.setAbsolutePosition(m_scoreBoardInfo.at(i).name.background.left, m_scoreBoardInfo.at(i).name.background.right, m_scoreBoardInfo.at(i).name.background.top + this->m_padding, m_scoreBoardInfo.at(i).name.background.bottom - this->m_padding);
		m_scoreBoardInfo.at(i).deposit.item.setAbsolutePosition(m_scoreBoardInfo.at(i).deposit.background.left, m_scoreBoardInfo.at(i).deposit.background.right, m_scoreBoardInfo.at(i).deposit.background.top + this->m_padding, m_scoreBoardInfo.at(i).deposit.background.bottom - this->m_padding);
		m_scoreBoardInfo.at(i).inventory.item.setAbsolutePosition(m_scoreBoardInfo.at(i).inventory.background.left, m_scoreBoardInfo.at(i).inventory.background.right, m_scoreBoardInfo.at(i).inventory.background.top + this->m_padding, m_scoreBoardInfo.at(i).inventory.background.bottom - this->m_padding);
	}
}

void PlayerInformation::updateSVG()
{
	/*float x = this->m_playerColorItem.left;
	float y = this->m_playerColorItem.top + this->m_BlockHeight * 0.5f;
	this->m_playerIcon.setAbsolutePosition(x, y);

	x = this->m_enemyColorItem.left;
	y = this->m_enemyColorItem.top + this->m_BlockHeight * 0.5f;
	this->m_enemyIcon.setAbsolutePosition(x, y);

	float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;
	x = this->m_enemyInventory.background.left + width * 0.5f;
	y = this->m_enemyInventory.background.top - this->m_iconSize * 0.4f;
	this->m_depositIcon.setAbsolutePosition(x, y);

	x = this->m_enemyDeposit.background.left + width * 0.5f;
	y = this->m_enemyDeposit.background.top - this->m_iconSize * 0.4f;
	this->m_inventoryIcon.setAbsolutePosition(x, y);*/
}

D2D1_RECT_F PlayerInformation::calculatePosition(float left, float bottom, float width, float height)
{
	return D2D1::RectF(left, (bottom - height), (left + width), bottom);
}

void PlayerInformation::scale()
{
	// Will be done at a later stage
}

void PlayerInformation::update()
{
	this->updateBackground();
	this->updateBars();
	this->updateTextAndColor();
	this->updateSVG();
}

void PlayerInformation::draw()
{
	this->drawBackground();
	this->drawBars();
	this->drawTextAndColor();
	this->drawSVG();
}

void PlayerInformation::drawBackground()
{
	////Player
	//this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.background, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.background, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.background, m_brush.Get());
	//this->setBrush(m_playerColor.m_color, 0.25f);
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.background, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.background, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.background, m_brush.Get());
	////Enemy
	//this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyName.background, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyInventory.background, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyDeposit.background, m_brush.Get());
	//this->setBrush(m_enemyColor.m_color, 0.25f);
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyName.background, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyInventory.background, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyDeposit.background, m_brush.Get());

	for (int i = 0; i < m_scoreBoardInfo.size(); i++)
	{
		this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity); //TODO separate player brush
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).name.background, m_brush.Get());
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).inventory.background, m_brush.Get());
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).deposit.background, m_brush.Get());

		this->setBrush(m_playerColor.m_color, 0.25f); //TODO separate player brush
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).name.background, m_brush.Get());
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).inventory.background, m_brush.Get());
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).deposit.background, m_brush.Get());
	}
}

void PlayerInformation::drawBars()
{
	////Player
	//this->setBrush(m_playerColor.m_color, m_playerColor.m_opacity);
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.bottomBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.bottomBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.bottomBar, m_brush.Get());

	//this->setBrush(m_playerColor.m_color, m_playerColor.m_opacity);
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerName.topBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerInventory.topBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerDeposit.topBar, m_brush.Get());
	//
	////Enemy
	//this->setBrush(m_enemyColor.m_color, m_enemyColor.m_opacity);
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyName.bottomBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyInventory.bottomBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyDeposit.bottomBar, m_brush.Get());

	//this->setBrush(m_enemyColor.m_color, m_enemyColor.m_opacity);
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyName.topBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyInventory.topBar, m_brush.Get());
	//Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyDeposit.topBar, m_brush.Get());

	for (int i = 0; i < m_scoreBoardInfo.size(); i++)
	{
		this->setBrush(m_enemyColor.m_color, m_enemyColor.m_opacity); //TODO separate player brush
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).name.bottomBar, m_brush.Get());
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).inventory.bottomBar, m_brush.Get());
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).deposit.bottomBar, m_brush.Get());

		this->setBrush(m_enemyColor.m_color, m_enemyColor.m_opacity); //TODO separate player brush
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).name.topBar, m_brush.Get());
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).inventory.topBar, m_brush.Get());
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(m_scoreBoardInfo.at(i).deposit.topBar, m_brush.Get());
	}
}

void PlayerInformation::drawTextAndColor()
{
	////Player
	//this->setBrush(m_playerColor.m_color, m_playerColor.m_opacity);
	////Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_playerColorItem, m_brush.Get());

	//this->m_playerName.item.draw();
	//this->m_playerInventory.item.draw();
	//this->m_playerDeposit.item.draw();

	////Enemy
	//this->setBrush(m_enemyColor.m_color, m_enemyColor.m_opacity);
	////Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_enemyColorItem, m_brush.Get());

	//this->m_enemyName.item.draw();
	//this->m_enemyInventory.item.draw();
	//this->m_enemyDeposit.item.draw();

	for (int i = 0; i < m_scoreBoardInfo.size(); i++)
	{
		this->setBrush(m_enemyColor.m_color, m_enemyColor.m_opacity); //TODO separate player brush

		m_scoreBoardInfo.at(i).name.item.draw();
		m_scoreBoardInfo.at(i).inventory.item.draw();
		m_scoreBoardInfo.at(i).deposit.item.draw();
	}
}

void PlayerInformation::drawSVG()
{
	this->m_playerIcon.render();
	this->m_enemyIcon.render();
	this->m_inventoryIcon.render();
	this->m_depositIcon.render();
}

void PlayerInformation::setSubWidgets(D2D1::Matrix3x2F matrix, MATRIX_TYPE type)
{
	switch (type)
	{
	case UIComponent::MATRIX_TYPE::ROTATION:
		this->m_playerIcon.setRotation(matrix);
		this->m_enemyIcon.setRotation(matrix);
		this->m_inventoryIcon.setRotation(matrix);
		this->m_depositIcon.setRotation(matrix);
		break;
	case UIComponent::MATRIX_TYPE::SCALE:
		this->m_playerIcon.setScale(matrix);
		this->m_enemyIcon.setScale(matrix);
		this->m_inventoryIcon.setScale(matrix);
		this->m_depositIcon.setScale(matrix);
		break;
	case UIComponent::MATRIX_TYPE::TRANSLATION:
		// We kinda need a special case for translation where we add the previous values togehter with the new ones
		this->m_playerIcon.setTranslation(matrix);
		this->m_enemyIcon.setTranslation(matrix);
		this->m_inventoryIcon.setTranslation(matrix);
		this->m_depositIcon.setTranslation(matrix);
		break;
	case UIComponent::MATRIX_TYPE::SKEW:
		this->m_playerIcon.setSkew(matrix);
		this->m_enemyIcon.setSkew(matrix);
		this->m_inventoryIcon.setSkew(matrix);
		this->m_depositIcon.setSkew(matrix);
		break;
	default:
		break;
	}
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
	
	//std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 24.0f);

	//m_playerName.item.setFormat(textFormat);
	//m_playerInventory.item.setFormat(textFormat);
	//m_playerDeposit.item.setFormat(textFormat);

	//m_enemyName.item.setFormat(textFormat);
	//m_enemyInventory.item.setFormat(textFormat);
	//m_enemyDeposit.item.setFormat(textFormat);

	//// Just in case an enemy player doesn't exist
	//m_enemyName.item.setText(L"Unkown");
	//m_enemyInventory.item.setText(L"-1");
	//m_enemyDeposit.item.setText(L"-1");

	this->updateBackground();
	this->updateBars();
	this->updateTextAndColor();

	//We still need to create the icons first to load in the correct file
	m_playerIcon = SVGLoader(GridPosition(0.0f, this->m_iconSize * 0.7f, 0.0f, this->m_iconSize * 0.7f), L"informationArrow.svg");
	m_enemyIcon = SVGLoader(GridPosition(0.0f, this->m_iconSize * 0.7f, 0.0f, this->m_iconSize * 0.7f), L"crown.svg");
	m_inventoryIcon = SVGLoader(GridPosition(0.0f, this->m_iconSize, 0.0f, this->m_iconSize), L"inventory.svg");
	m_depositIcon = SVGLoader(GridPosition(0.0f, this->m_iconSize, 0.0f, this->m_iconSize), L"depositIcon.svg");

	this->updateSVG();
}

void PlayerInformation::updatePlayerInformation(std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color)
{
	/*this->m_playerName.item.setText(name);
	this->m_playerInventory.item.setText(inventoryAmount);
	this->m_playerDeposit.item.setText(depositAmount);
	this->m_playerColor.m_color = color;*/

	if (m_scoreBoardInfo.size() > 0)
	{

		//row newEntry;
		m_scoreBoardInfo.at(0).name.item.setText(name);
		m_scoreBoardInfo.at(0).inventory.item.setText(inventoryAmount);
		m_scoreBoardInfo.at(0).deposit.item.setText(depositAmount);
	}

	//m_scoreBoardInfo.push_back(newEntry);

	this->m_playerColor.m_color = color; //TODO fix this
}

void PlayerInformation::updateEnemyInformation(std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color)
{
	/*this->m_enemyName.item.setText(name);
	this->m_enemyInventory.item.setText(inventoryAmount);
	this->m_enemyDeposit.item.setText(depositAmount);
	this->m_enemyColor.m_color = color;*/


	//row newEntry;
	/*m_scoreBoardInfo.at(1).name.item.setText(name);
	m_scoreBoardInfo.at(1).inventory.item.setText(inventoryAmount);
	m_scoreBoardInfo.at(1).deposit.item.setText(depositAmount);

	m_scoreBoardInfo.at(1).name.item.setFormat(textFormat);
	m_scoreBoardInfo.at(1).name.item.setFormat(textFormat);
	m_scoreBoardInfo.at(1).name.item.setFormat(textFormat);*/

	//m_scoreBoardInfo.push_back(newEntry);

	this->m_enemyColor.m_color = color; //TODO fix this
}

void PlayerInformation::createNewEntry(std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color)
{
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 24.0f);

	row newEntry;
	newEntry.name.item.setText(name);
	newEntry.inventory.item.setText(inventoryAmount);
	newEntry.deposit.item.setText(depositAmount);

	newEntry.name.item.setFormat(textFormat);
	newEntry.inventory.item.setFormat(textFormat);
	newEntry.deposit.item.setFormat(textFormat);

	m_scoreBoardInfo.push_back(newEntry);

	this->m_enemyColor.m_color = color; //TODO fix this

	this->updateBackground();
	this->updateBars();
	this->updateTextAndColor();
}
