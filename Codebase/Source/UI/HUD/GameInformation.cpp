#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "Network.h"
#include "Controls.h"
#include "GameInformation.h"


void PlayerInfo::draw(const D2D1::Matrix3x2F& transform)
{
	m_UIRoot->render();
	//m_position.background->render();
	//m_player.background->render();
	//m_bag.background->render();
	//m_deposit.background->render();
	//m_ping.background->render();

	//m_position.text->render();
	//m_player.text->render();
	//m_bag.text->render();
	//m_deposit.text->render();
	//m_ping.text->render();
}

PlayerInfo::PlayerInfo() noexcept
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	m_UIRoot = std::make_shared<UIGroup>();

	//Base for the UI
	//GridPosition::GridPosition(GRID_X x, GRID_Y y, float width, float height, GRID_POSITION_TYPE positionType)

	// use this for text maybe?
	//GridPosition::GridPosition(float2 position, float2 size, HorAlign horAlign, VerAlign verAlign)

	//GridPosition(float2(0, 0), float2(screenSize.x * 0.30f, screenSize.y * 0.70f), HorAlign::Center, VerAlign::Center));

	//0.0 IS TOP LEFT

	//Player background
	m_player.background = std::make_shared<UIRectangle>(GridPosition(float2(m_screenPadding, screenSize.y - m_screenPadding), m_backgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_player.background->setRoundness(25.0f);
	m_player.background->setSolidFillColor(Color(0x2b212a, 0.5f));
	m_player.background->setSolidOutline(UIPalette::V2::DarkRed, m_outlineSize);

	//Leaderboard position
	float left = m_player.background->getAbsolutePositon().m_left + m_positionBoxPadding;
	float right = left + m_positionBackgroundSize.x;
	float top = m_player.background->getAbsolutePositon().m_top - m_positionBoxPadding;
	float bottom = m_player.background->getAbsolutePositon().m_bottom + m_positionBoxPadding;

	m_position.background = std::make_shared<UIRectangle>(GridPosition(left, right, top, bottom));
	m_position.background->setSolidFillColor(Color(0x2b212a, 0.5f));

	m_position.text = std::make_shared<Text>(
		m_position.background->getLocalRect(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_positionFontSize,
			DWRITE_TEXT_ALIGNMENT_LEADING,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"POSITION"
	);
	m_position.text->setColor(UIPalette::White);


	D2D1_RECT_F rect = m_player.background->getLocalRect();
	m_player.text = std::make_shared<Text>(
		//GridPosition(float2(100,100), m_backgroundSize, HorAlign::Center, VerAlign::Center),
		GridPosition(rect),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General, 
			m_playerAndItemFontSize, 
			DWRITE_TEXT_ALIGNMENT_LEADING, 
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER), 
		L"NAME"
	);
	m_player.text->setColor(UIPalette::V2::DarkRed);


	//Bag
	m_bag.background = std::make_shared<UIRectangle>(GridPosition());
	m_bag.text = std::make_shared<Text>(
		GridPosition(), 
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General, 
			m_playerAndItemFontSize, 
			DWRITE_TEXT_ALIGNMENT_LEADING, 
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"BAG");
	m_bag.text->setColor(UIPalette::V2::Orange);

	//Deposit
	m_deposit.background = std::make_shared<UIRectangle>(GridPosition());
	m_deposit.text = std::make_shared<Text>(
		GridPosition(), 
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General, 
			m_playerAndItemFontSize, 
			DWRITE_TEXT_ALIGNMENT_LEADING, 
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER), 
		L"DEPOSIT");
	m_deposit.text->setColor(UIPalette::V2::Orange);

	//Ping
	m_ping.background = std::make_shared<UIRectangle>(GridPosition());
	m_ping.text = std::make_shared<Text>(
		GridPosition(), 
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General, 
			m_playerAndItemFontSize, 
			DWRITE_TEXT_ALIGNMENT_LEADING, 
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER), 
		L"PING");
	m_ping.text->setColor(UIPalette::V2::Orange);

	//Set up Hirachry?
	m_UIRoot->addChild(m_player.background);

	m_player.background->addChild(m_player.text);
	m_player.background->addChild(m_position.background);
	m_player.background->addChild(m_bag.background);
	m_player.background->addChild(m_deposit.background);
	m_player.background->addChild(m_ping.background);

	m_position.background->addChild(m_position.text);
	m_bag.background->addChild(m_bag.text);
	m_deposit.background->addChild(m_deposit.text);
	m_ping.background->addChild(m_ping.text);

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
	m_player.background->setSolidOutline(color, m_outlineSize);
	m_player.text->setColor(color);
}

void PlayerInfo::updatePing(int ping)
{
	m_ping.text->setText(std::to_wstring(ping) + L" ms");
}

void GameInformation::update()
{
	for (int i = 0; i < m_leaderboard.size(); i++)
	{
		m_leaderboard.at(i).move(float2(0.0f, float(i) * (m_cellSize + m_padding)));
		//m_leaderboard.at(i).setTranslation(float2(0.0f, 100*i));
	}

	/*
						for (size_t iPlayer = 0; iPlayer < playerPerTeam; iPlayer++)
					{
						int columnI = teamColumnI;
						int rowI = teamRowI + (int)iPlayer + 1;
						const UIRect rect = cellRect.move(float2(outlineSize) + float2((float)columnI, (float)rowI) * (cellSize + float2(outlineSize)));

						std::shared_ptr<PlayerUI> node = std::make_shared<PlayerUI>(GridPosition(rect));
						bodyGroup->addChild(node);
						m_playerUIs[playerIdx] = node;
						playerIdx++;
					}
	*/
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


GameInformation::GameInformation() noexcept
{
	m_playerAnditemformat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_playerAndItemFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_positionformat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_positionFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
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
	this->update();
}

//Gets called when
void GameInformation::createPlayerEntry(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping)
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	m_leaderboard.size();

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
		//m_localPlayer = newEntry;
		//m_localPlayer = PlayerInfo();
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

int GameInformation::getSize() const
{
	return (int)m_leaderboard.size();
}
