#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "Network.h"
#include "Controls.h"
#include "GameInformation.h"


void PlayerInfo::draw(const D2D1::Matrix3x2F& transform)
{
	m_UIRoot->render();
}

PlayerInfo::PlayerInfo() noexcept
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	m_UIRoot = std::make_shared<UIGroup>();

	//0.0 IS TOP LEFT

	//Player background
	float2 baseCoordinates = float2(m_screenPaddingLeft, screenSize.y - m_screenPaddingBottom);
	m_player.background = std::make_shared<UIRectangle>(GridPosition(baseCoordinates, m_backgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_player.background->setRoundness(m_backgroundRoundness);
	m_player.background->setSolidFillColor(Color(0x251F25, 0.5f));
	m_player.background->setSolidOutline(UIPalette::V2::DarkRed, m_outlineSize);

	//Position in leaderboard
	float2 positionCoordinates = float2(baseCoordinates.x + m_positionBoxPadding, baseCoordinates.y - m_positionBoxPadding);
	m_position.background = std::make_shared<UIRectangle>(GridPosition(positionCoordinates, m_positionBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_position.background->setSolidFillColor(Color(0x3E3546, 1.0f));
	m_position.background->setRoundness(m_item_roundness);

	m_position.text = std::make_shared<Text>(
		m_position.background->getLocalRect(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_positionFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"POSITION"
	);
	m_position.text->setColor(UIPalette::White);

	//Ping
	float2 pingCoordinates = float2(baseCoordinates.x + m_backgroundSize.x + m_ItemBoxPadding, baseCoordinates.y - m_ItemBoxPadding);
	m_ping.background = std::make_shared<UIRectangle>(GridPosition(pingCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_ping.background->setSolidFillColor(Color(0x3E3546, 1.0f));
	m_ping.background->setRoundness(m_item_roundness);

	m_ping.text = std::make_shared<Text>(
		m_ping.background->getLocalRect(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_pingFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"PING");
	m_ping.text->setColor(UIPalette::White);

	//Deposit
	float2 depositCoordinates = float2(baseCoordinates.x + m_backgroundSize.x - m_ItemBoxPadding - m_itemBackgroundSize.x, baseCoordinates.y - m_ItemBoxPadding);
	m_deposit.background = std::make_shared<UIRectangle>(GridPosition(depositCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_deposit.background->setSolidFillColor(Color(0x3E3546, 1.0f));
	m_deposit.background->setRoundness(m_item_roundness);

	m_deposit.text = std::make_shared<Text>(
		m_deposit.background->getLocalRect(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_itemFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"DEPOSIT");
	m_deposit.text->setColor(UIPalette::White);

	//Bag
	float2 bagCoordinates = float2(depositCoordinates.x - m_ItemBoxPaddingInternal - m_itemBackgroundSize.x, baseCoordinates.y - m_ItemBoxPadding);
	m_bag.background = std::make_shared<UIRectangle>(GridPosition(bagCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_bag.background->setSolidFillColor(Color(0x3E3546, 1.0f));
	m_bag.background->setRoundness(m_item_roundness);

	m_bag.text = std::make_shared<Text>(
		m_bag.background->getLocalRect(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General, 
			m_itemFontSize, 
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"BAG");
	m_bag.text->setColor(Color(0x7F708A, 1.0f));

	//Player name
	float2 nameCoordinates = float2(positionCoordinates.x + m_positionBackgroundSize.x + m_ItemBoxPaddingInternal, positionCoordinates.y);
	m_player.text = std::make_shared<Text>(
		GridPosition(nameCoordinates, m_nameTextBoxSize, HorAlign::Left, VerAlign::Bottom),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_playerFontSize,
			DWRITE_TEXT_ALIGNMENT_LEADING,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"NAME"
	);
	m_player.text->setColor(Color(UIPalette::White));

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
	if (position == 1) 
	{
		//change color to gold
		m_position.text->getFillBrush().createLinearGradient(
			float2(m_position.background->getLocalRect().bottom, m_position.background->getLocalRect().left),
			float2(m_position.background->getLocalRect().top, m_position.background->getLocalRect().right),
			{
			D2D1::GradientStop(0.3f, D2D1::ColorF(0xF9C22B, 1.0f)),
			D2D1::GradientStop(0.7f, D2D1::ColorF(0xF4851C, 1.0f)),
			});
		//m_position.text->setColor(UIPalette::V2::LightOrange);
	}
	else if (position == 2)
	{
		//change color to silver
		//m_position.text->setColor(UIPalette::V2::Blue);
		m_position.text->getFillBrush().createLinearGradient(
			float2(m_position.background->getLocalRect().bottom, m_position.background->getLocalRect().left + m_positionBoxPadding),
			float2(m_position.background->getLocalRect().top, m_position.background->getLocalRect().right - m_positionBoxPadding),
			{
			D2D1::GradientStop(0.0f, D2D1::ColorF(0x9BABB2, 1.0f)),
			D2D1::GradientStop(1.0f, D2D1::ColorF(0x7E718A, 1.0f)),
			});
	}
	else if (position == 3)
	{
		//change color to bronze
		//m_position.text->setColor(UIPalette::V2::Green);
		m_position.text->getFillBrush().createLinearGradient(
			float2(m_position.background->getLocalRect().bottom, m_position.background->getLocalRect().left + m_positionBoxPadding),
			float2(m_position.background->getLocalRect().top, m_position.background->getLocalRect().right - m_positionBoxPadding),
			{
			D2D1::GradientStop(0.0f, D2D1::ColorF(0xE6904E, 1.0f)),
			D2D1::GradientStop(1.0f, D2D1::ColorF(0xCD683D, 1.0f)),
			});
	}
	else
	{
		//white
		m_position.text->setColor(UIPalette::White);
	}
}

void PlayerInfo::updateName(std::wstring name)
{
	//Apperantly there is no easy way to convert wstring to uppercase ,so here we are going from wstring to string to wstring #pain
	std::string str;
	size_t size;
	str.resize(name.length());
	wcstombs_s(&size, &str[0], str.size() + 1, name.c_str(), name.size());
	std::transform(str.begin(), str.end(), str.begin(), ::toupper);

	std::wstring upperName;
	upperName.resize(str.length());
	mbstowcs_s(&size, &upperName[0], upperName.size() + 1, str.c_str(), str.size());

	m_player.text->setText(upperName);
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

void PlayerInfo::updateScoreboard(int i, int nrOfPlayers)
{
	float left = 0.0f;

	float up = float(nrOfPlayers - i) * (m_backgroundSize.y + m_scoreboardPadding);

	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	float2 baseCoordinates = float2(m_screenPaddingLeft, screenSize.y - m_screenPaddingBottom - up);
	float2 positionCoordinates = float2(baseCoordinates.x + m_positionBoxPadding, baseCoordinates.y - m_positionBoxPadding);
	float2 pingCoordinates = float2(baseCoordinates.x + m_backgroundSize.x + m_ItemBoxPadding, baseCoordinates.y - m_ItemBoxPadding);
	float2 depositCoordinates = float2(baseCoordinates.x + m_backgroundSize.x - m_ItemBoxPadding - m_itemBackgroundSize.x, baseCoordinates.y - m_ItemBoxPadding);
	float2 bagCoordinates = float2(depositCoordinates.x - m_ItemBoxPaddingInternal - m_itemBackgroundSize.x, baseCoordinates.y - m_ItemBoxPadding);
	float2 nameCoordinates = float2(positionCoordinates.x + m_positionBackgroundSize.x + m_ItemBoxPaddingInternal, positionCoordinates.y);

	m_player.background->setGridPosition(GridPosition(baseCoordinates, m_backgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_player.text->setGridPosition(GridPosition(nameCoordinates, m_nameTextBoxSize, HorAlign::Left, VerAlign::Bottom));

	m_position.background->setGridPosition(GridPosition(positionCoordinates, m_positionBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_position.text->setGridPosition(m_position.background->getLocalRect());

	m_ping.background->setGridPosition(GridPosition(pingCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_ping.text->setGridPosition(m_ping.background->getLocalRect());

	m_deposit.background->setGridPosition(GridPosition(depositCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_deposit.text->setGridPosition(m_deposit.background->getLocalRect());

	m_bag.background->setGridPosition(GridPosition(bagCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_bag.text->setGridPosition(m_bag.background->getLocalRect());

	//m_UIRoot->setGridPosition(GridPosition(baseCoordinates, m_backgroundSize, HorAlign::Left, VerAlign::Bottom));
	//m_UIRoot->move(float2(left, up));
}

const float2 PlayerInfo::getBackgroundSize()
{
	return m_backgroundSize;
}

const float2 PlayerInfo::getItemSize()
{
	return m_itemBackgroundSize;
}

const float PlayerInfo::getScreenPaddingLeft()
{
	return m_screenPaddingLeft;
}

const float PlayerInfo::getScreenPaddingBottom()
{
	return m_screenPaddingBottom;
}

const float PlayerInfo::getItemPaddingInternal()
{
	return m_ItemBoxPaddingInternal;
}

const float PlayerInfo::getItemPadding()
{
	return m_ItemBoxPadding;
}

const float PlayerInfo::getScoreboardPadding()
{
	return m_scoreboardPadding;
}

void GameInformation::update()
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	float xCoord = m_localPlayer.getScreenPaddingLeft() + m_localPlayer.getBackgroundSize().x - m_localPlayer.getItemPadding() - m_localPlayer.getItemSize().x;
	float yCoord = screenSize.y - m_localPlayer.getScreenPaddingBottom() - m_localPlayer.getBackgroundSize().y - m_iconPadding;
	float2 DepositCoordinates = float2(xCoord, yCoord);
	float2 bagCoordinates = float2(xCoord - m_localPlayer.getItemPaddingInternal() - m_localPlayer.getItemSize().x, yCoord);


	if (Controls::controlDown(Controls::SCOREBOARD))
	{
		float up = float(this->getSize() - 1) * (m_localPlayer.getBackgroundSize().y + m_localPlayer.getScoreboardPadding());
		bagCoordinates = float2(bagCoordinates.x, bagCoordinates.y - up);
		DepositCoordinates = float2(DepositCoordinates.x, DepositCoordinates.y - up);
		m_bagIcon.setGridPosition(GridPosition(bagCoordinates, m_iconSize, HorAlign::Left, VerAlign::Bottom));
		m_depositIcon.setGridPosition(GridPosition(DepositCoordinates, m_iconSize, HorAlign::Left, VerAlign::Bottom));
	}
	else 
	{
		m_bagIcon.setGridPosition(GridPosition(bagCoordinates, m_iconSize, HorAlign::Left, VerAlign::Bottom));
		m_depositIcon.setGridPosition(GridPosition(DepositCoordinates, m_iconSize, HorAlign::Left, VerAlign::Bottom));
	}

	for (int i = 0; i < m_leaderboard.size(); i++)
	{
		m_leaderboard.at(i).updateScoreboard(i, m_leaderboard.size() - 1);
	}
	m_localPlayer.updateScoreboard(0, 0);
}

void GameInformation::draw(const D2D1::Matrix3x2F& transform)
{
	m_bagIcon.render();
	m_depositIcon.render();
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
	//m_playerAnditemformat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_itemFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	//m_positionformat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_positionFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_bagIcon = SVGLoader(GridPosition(0.0f, 0.0f, m_iconSize.y, m_iconSize.x), L"LeaderboardBag.svg");
	m_depositIcon = SVGLoader(GridPosition(0.0f, 0.0f, m_iconSize.y, m_iconSize.x), L"LeaderboardDeposit.svg");
}

void GameInformation::updateLeaderboard(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping)
{
	for (int i = 0; i < m_leaderboard.size(); i++)
	{
		if (m_leaderboard.at(i).getLeaderboardPosition() == leaderboardPosition + 1)
		{
			m_leaderboard.at(i).updateName(name);
			m_leaderboard.at(i).updateBag(bag);
			m_leaderboard.at(i).updateDeposit(deposit);
			m_leaderboard.at(i).updatePlayerColor(color);
			m_leaderboard.at(i).updatePing(ping);
			m_leaderboard.at(i).updatePosition(leaderboardPosition + 1);

			// Update which entry the player is
			if (id == Network::getInstance()->getClientId())
			{
				m_localPlayer.updateBag(bag);
				m_localPlayer.updateDeposit(deposit);
				m_localPlayer.updatePing(ping);
				m_localPlayer.updatePosition(leaderboardPosition + 1);
			}
		}
	}
	this->update();
}

//Gets called when
void GameInformation::createPlayerEntry(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping)
{
	PlayerInfo newEntry;

	newEntry.updateID(id);
	newEntry.updatePosition(leaderboardPosition + 1);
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
		m_localPlayer.updatePosition(leaderboardPosition + 1);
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
		//m_localPlayer.updateBag(m_pickUpChange);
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
