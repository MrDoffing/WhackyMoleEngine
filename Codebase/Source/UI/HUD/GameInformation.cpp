#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "Network.h"
#include "Controls.h"
#include "GameInformation.h"


PlayerInfo::PlayerInfo(GridPosition position) noexcept
{
	//TODO: figure out UI groups maybe?
	// I do not care were things are located in the leaderboard here, just within the individual component
	// 
	// 
	//Base leaderboard
	const UIRect cellRect = UIRect(UIComponent::getLocalRect());
	const float2 cellSize = cellRect.size();
	const float2 checkboxSize(27, 27);
	const UIRect checkboxRect = UIRect(
		cellRect.left, 
		(cellRect.top + cellRect.bottom) / 2 - checkboxSize.y / 2, 
		cellRect.left + checkboxSize.x, 
		(cellRect.top + cellRect.bottom) / 2 + checkboxSize.y / 2).move(float2(12.f + (cellSize.y - checkboxSize.y) / 2, 0.f)
		);
	const UIRect base = UIRect(UIComponent::getLocalRect());

	D2D1_RECT_F rect = checkboxRect;
	//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(rect));
	//cellGroup->addChild(node);
	//this->checkboxRectangle = node;
	//node->setSolidFillColor(UIPalette::DarkPurple);
	//node->setSolidOutline(UIPalette::White, 3.f);
	//node->setRoundness(2.f);



	const float backgroundWidth = 725.0f;
	const float backgroundHight = 115.0f;
	D2D1_RECT_F background;
	m_player.background = std::make_shared<UIRectangle>(GridPosition(rect)); //??? how do I set size and position again
	m_player.background->setRoundness(2.0f);
	m_player.background->setSolidFillColor(UIPalette::BlackPurple);
	m_player.background->setSolidOutline(playerColor, 10.0f);

	D2D1_RECT_F textPosition;
	m_player.text = std::make_shared<Text>(
		GridPosition(textPosition),
		UITextFormats::CreateFormat(UIFonts::GameUI::General, cellSize.y / 2, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"NAME");


	//Leaderboard position
	

	//Bag

	//Deposit


	//Ping
}

const int PlayerInfo::getLeaderboardPosition()
{
	return std::stoi(m_position.text->getText());
}

void PlayerInfo::updateID(ClientID id)
{
	m_id = id;
}

void PlayerInfo::updatePosition(int position)
{
	m_position.text->setText(std::to_wstring(position));
}

void PlayerInfo::updateName(std::wstring name)
{
	m_player.text->setText(name);
}

void PlayerInfo::updateBag(int bag)
{
	m_bag.text->setText(std::to_wstring(bag));
}

void PlayerInfo::updateDeposit(int deposit)
{
	m_deposit.text->setText(std::to_wstring(deposit));
}

void PlayerInfo::updatePlayerColor(UINT32 color)
{
	m_player.background->setSolidOutline(color, 10.0f);
	m_player.text->setColor(color);
}

void PlayerInfo::updatePing(int ping)
{
	m_ping.text->setText(std::to_wstring(ping) + L" ms");
}

void GameInformation::update()
{
	if (Controls::controlDown(Controls::SCOREBOARD))
	{
		//Draw full leaderboard
		for (int i = 0; i < m_leaderboard.size(); i++)
		{

		}

	}
	else
	{

	}
}

void GameInformation::draw(const D2D1::Matrix3x2F& transform)
{
	//test version
	/*
	if (Controls::controlDown(Controls::SCOREBOARD))
	{
		//Draw player and top 3
	}
	*/
	if (Controls::controlDown(Controls::SCOREBOARD))
	{
		//Draw full leaderboard
		for (int i = 0; i < m_leaderboard.size(); i++)
		{

		}

	}
	else
	{

	}
}


GameInformation::GameInformation(GridPosition position) noexcept
{

}

void GameInformation::updateLeaderboard(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping)
{
	for (int i = 0; i < m_leaderboard.size(); i++)
	{
		if (m_leaderboard.at(i).getLeaderboardPosition() == leaderboardPosition)
		{
			m_leaderboard.at(i).updateName(name);
			m_leaderboard.at(i).updateBag(bag);
			m_leaderboard.at(i).updateDeposit(deposit);
			m_leaderboard.at(i).updatePlayerColor(color);
			m_leaderboard.at(i).updatePing(ping);

			// Update which entry the player is
			if (id == Network::getInstance()->getClientId())
				m_leaderboard.at(i).updatePosition(i);
		}
	}
}

//Gets called when
void GameInformation::createPlayerEntry(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping)
{
	PlayerInfo newEntry;

	newEntry.updateID(id);

	m_leaderboard.push_back(newEntry);




	newEntry.id = id;
	newEntry.entryIndex = entryIndex;

	newEntry.name.item.setText(name);
	newEntry.inventory.item.setText(inventoryAmount);
	newEntry.deposit.item.setText(depositAmount);
	newEntry.ping.item.setText(std::to_wstring(ping) + L" ms");

	newEntry.name.item.setFormat(textFormat);
	newEntry.inventory.item.setFormat(textFormat);
	newEntry.deposit.item.setFormat(textFormat);
	newEntry.ping.item.setFormat(pingFormat);

	newEntry.color.m_color = color;

	this->updateBackground();
	this->updateBars();
	this->updateTextAndColor();
	this->updateSVG();
}

void GameInformation::clearEntries()
{
	m_leaderboard.clear();
	m_leaderboard.at(0).updatePosition(0);
	//m_playerIndex = 0;
}

void GameInformation::bagChange(int change, float timer)
{
	/*Does and effect to tell the player if they gained or lost minerals. Only applies the player, not the opponents.
	should flash [+5] in full white and then fade to standard color.
	should flash [-5] in full red and then fade to standard color.
	*/
	float m_pickUpTimer = 0.0f;
	float m_pickUpTimer2 = 0.0f;
	int m_pickUpChange = 0;

	if (m_pickUpTimer > 0.f && m_pickUpChange > 0 && change > 0)
		m_pickUpChange += change; // positive change
	else if (m_pickUpTimer > 0.f && m_pickUpChange < 0 && change < 0)
		m_pickUpChange += change; // negative change
	else {
		m_pickUpChange = change; // set change
	}

	m_pickUpTimer = timer;
	m_pickUpTimer2 = 0.0f;
	m_pickUpText.setOpacity(1.0f);

	if (m_pickUpChange < 0)
		m_pickUpText.setText(std::to_wstring(m_pickUpChange));
	else if (m_pickUpChange == 0)
		m_pickUpText.setText(L"-" + std::to_wstring(m_pickUpChange));
	else
		m_pickUpText.setText(L"+" + std::to_wstring(m_pickUpChange));
}

void GameInformation::update(double dt)
{
}

int GameInformation::getSize() const
{
	return (int)m_leaderboard.size();
}
