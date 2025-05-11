#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "Network.h"
#include "Controls.h"
#include "GameInformation.h"


void PlayerInfo::draw(const D2D1::Matrix3x2F& transform)
{
	m_position.background->render();
	m_player.background->render();
	m_bag.background->render();
	m_deposit.background->render();
	m_ping.background->render();

	m_position.text->render();
	m_player.text->render();
	m_bag.text->render();
	m_deposit.text->render();
	m_ping.text->render();
}

PlayerInfo::PlayerInfo(GridPosition position) noexcept
{
	m_UIRoot = std::make_shared<UIGroup>();
	//TODO: figure out UI groups maybe?
	// I do not care were things are located in the leaderboard here, just within the individual component
	// 
	// 
	//Base leaderboard
	//const UIRect cellRect = UIRect(UIComponent::getLocalRect());
	//const float2 cellSize = cellRect.size();
	//const float2 checkboxSize(27, 27);
	//const UIRect checkboxRect = UIRect(
	//	cellRect.left, 
	//	(cellRect.top + cellRect.bottom) / 2 - checkboxSize.y / 2, 
	//	cellRect.left + checkboxSize.x, 
	//	(cellRect.top + cellRect.bottom) / 2 + checkboxSize.y / 2).move(float2(12.f + (cellSize.y - checkboxSize.y) / 2, 0.f)
	//	);
	//const UIRect base = UIRect(UIComponent::getLocalRect());

	//D2D1_RECT_F rect = checkboxRect;
	//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(rect));
	//cellGroup->addChild(node);
	//this->checkboxRectangle = node;
	//node->setSolidFillColor(UIPalette::DarkPurple);
	//node->setSolidOutline(UIPalette::White, 3.f);
	//node->setRoundness(2.f);



	const float backgroundWidth = 725.0f;
	const float backgroundHight = 115.0f;

	D2D1_RECT_F background;

	//Player
	m_player.background = std::make_shared<UIRectangle>(GridPosition(position)); //??? how do I set size and position again
	m_player.background->setRoundness(2.0f);
	m_player.background->setSolidFillColor(UIPalette::BlackPurple);
	m_player.background->setSolidOutline(UIPalette::V2::DarkRed, 10.0f);
	m_player.text = std::make_shared<Text>(GridPosition(position),UITextFormats::CreateFormat(UIFonts::GameUI::General, m_playerAndItemFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"NAME");


	//Leaderboard position
	m_position.background = std::make_shared<UIRectangle>(GridPosition(position));
	m_position.text = std::make_shared<Text>(GridPosition(position), UITextFormats::CreateFormat(UIFonts::GameUI::General, m_positionFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"POSITION");

	//Bag
	m_bag.background = std::make_shared<UIRectangle>(GridPosition(position));
	m_bag.text = std::make_shared<Text>(GridPosition(position), UITextFormats::CreateFormat(UIFonts::GameUI::General, m_playerAndItemFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"BAG");

	//Deposit
	m_deposit.background = std::make_shared<UIRectangle>(GridPosition(position));
	m_deposit.text = std::make_shared<Text>(GridPosition(position), UITextFormats::CreateFormat(UIFonts::GameUI::General, m_playerAndItemFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"DEPOSIT");

	//Ping
	m_ping.background = std::make_shared<UIRectangle>(GridPosition(position));
	m_ping.text = std::make_shared<Text>(GridPosition(position), UITextFormats::CreateFormat(UIFonts::GameUI::General, m_playerAndItemFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"PING");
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
		for (int i = 0; i < m_leaderboard.size(); i++)
		{
			//Draw full leaderboard
			m_leaderboard.at(i).render();
		}

	}
	else
	{
		//Draw only player
		m_localPlayer.render();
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
			{
				m_localPlayer.updateBag(bag);
				m_localPlayer.updateDeposit(deposit);
				m_localPlayer.updatePing(ping);
				//m_leaderboard.at(i).updatePosition(i);
			}
		}
	}
}

//Gets called when
void GameInformation::createPlayerEntry(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping)
{
	PlayerInfo newEntry;

	newEntry.updateID(id);
	newEntry.updatePosition(leaderboardPosition);
	newEntry.updateName(name);
	newEntry.updateBag(bag);
	newEntry.updateDeposit(deposit);
	newEntry.updatePlayerColor(color);
	newEntry.updatePing(ping);

	m_leaderboard.push_back(newEntry);

	if (id == Network::getInstance()->getClientId())
	{
		m_localPlayer.updateID(id);
		m_localPlayer.updatePosition(leaderboardPosition);
		m_localPlayer.updateName(name);
		m_localPlayer.updateBag(bag);
		m_localPlayer.updateDeposit(deposit);
		m_localPlayer.updatePlayerColor(color);
		m_localPlayer.updatePing(ping);
	}


	this->update();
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
	//m_localPlayer.updateBag();
	//m_pickUpText.setOpacity(1.0f);

	if (m_pickUpChange < 0)
	{
		//m_pickUpText.setText(std::to_wstring(m_pickUpChange));
	}
	else if (m_pickUpChange == 0)
	{
		//m_pickUpText.setText(L"-" + std::to_wstring(m_pickUpChange));
	}
	else
	{
		//m_pickUpText.setText(L"+" + std::to_wstring(m_pickUpChange));
	}
}

void GameInformation::update(double dt)
{
}

int GameInformation::getSize() const
{
	return (int)m_leaderboard.size();
}
