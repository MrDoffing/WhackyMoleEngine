#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "Network.h"
#include "Controls.h"
#include "GameInformation.h"
#include "Localization.h"

PlayerInfo::PlayerInfo() noexcept
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	
	
	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);

	//0.0 IS TOP LEFT

	//Player background
	float2 baseCoordinates = float2(0.f, 0.f);
	m_player.background = std::make_shared<UIRectangle>(UIPosition(baseCoordinates, m_backgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_player.background->setRoundness(m_backgroundRoundness);
	m_player.background->setSolidFillColor(Color(0x251F25, 0.5f));
	m_player.background->setSolidOutline(UIPalette::V2::DarkRed, m_outlineSize);

	//Position in leaderboard
	float2 positionCoordinates = float2(baseCoordinates.x + m_positionBoxPadding, baseCoordinates.y - m_positionBoxPadding);
	m_position.background = std::make_shared<UIRectangle>(UIPosition(positionCoordinates, m_positionBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_position.background->setSolidFillColor(Color(0x3E3546, 1.0f));
	m_position.background->setRoundness(m_item_roundness);

	m_position.text = std::make_shared<Text>(
		m_position.background->getUIPosition().getRect(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_positionFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.position")
	);
	m_position.text->setColor(UIPalette::White);

	//Ping
	float2 pingCoordinates = float2(baseCoordinates.x + m_backgroundSize.x + m_ItemBoxPadding, baseCoordinates.y - m_ItemBoxPadding);
	m_ping.background = std::make_shared<UIRectangle>(UIPosition(pingCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_ping.background->setSolidFillColor(Color(0x3E3546, 1.0f));
	m_ping.background->setRoundness(m_item_roundness);

	m_ping.text = std::make_shared<Text>(
		m_ping.background->getUIPosition().getRect(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_pingFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"ping"
	);
	m_ping.text->setColor(UIPalette::White);

	//Deposit
	float2 depositCoordinates = float2(baseCoordinates.x + m_backgroundSize.x - m_ItemBoxPadding - m_itemBackgroundSize.x, baseCoordinates.y - m_ItemBoxPadding);
	m_deposit.background = std::make_shared<UIRectangle>(UIPosition(depositCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_deposit.background->setSolidFillColor(Color(0x3E3546, 1.0f));
	m_deposit.background->setRoundness(m_item_roundness);

	m_deposit.text = std::make_shared<Text>(
		m_deposit.background->getUIPosition().getRect(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_itemFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.common.deposit")
	);
	m_deposit.text->setColor(UIPalette::White);

	//Bag
	float2 bagCoordinates = float2(depositCoordinates.x - m_ItemBoxPaddingInternal - m_itemBackgroundSize.x, baseCoordinates.y - m_ItemBoxPadding);
	m_bag.background = std::make_shared<UIRectangle>(UIPosition(bagCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_bag.background->setSolidFillColor(Color(0x3E3546, 1.0f));
	m_bag.background->setRoundness(m_item_roundness);

	m_bag.text = std::make_shared<Text>(
		m_bag.background->getUIPosition().getRect(),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_itemFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.bag")
	);
	m_bag.text->setColor(Color(0x7F708A, 1.0f));

	//Player name
	float2 nameCoordinates = float2(positionCoordinates.x + m_positionBackgroundSize.x + m_ItemBoxPaddingInternal, positionCoordinates.y);
	m_player.text = std::make_shared<Text>(
		UIPosition(nameCoordinates, m_nameTextBoxSize, HorAlign::Left, VerAlign::Bottom),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_playerFontSize,
			DWRITE_TEXT_ALIGNMENT_LEADING,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.common.name")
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
			float2(m_position.background->getUIPosition().getRect().bottom, m_position.background->getUIPosition().getRect().left),
			float2(m_position.background->getUIPosition().getRect().top, m_position.background->getUIPosition().getRect().right),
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
			float2(m_position.background->getUIPosition().getRect().bottom, m_position.background->getUIPosition().getRect().left + m_positionBoxPadding),
			float2(m_position.background->getUIPosition().getRect().top, m_position.background->getUIPosition().getRect().right - m_positionBoxPadding),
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
			float2(m_position.background->getUIPosition().getRect().bottom, m_position.background->getUIPosition().getRect().left + m_positionBoxPadding),
			float2(m_position.background->getUIPosition().getRect().top, m_position.background->getUIPosition().getRect().right - m_positionBoxPadding),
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
	std::string str = wstr2str(name);
	std::transform(str.begin(), str.end(), str.begin(), ::toupper);
	std::wstring upperName = str2wstr(str);
	m_player.text->setText(upperName);
	m_player.text->setLineBreakFormat(LineBreakFormat::Truncating);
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
	std::wstring pingText = std::to_wstring(ping);
	std::wstring msText = L"ms";
	m_ping.text->setText(pingText + L" " + msText);
}

void PlayerInfo::updateScoreboard()
{
	float2 baseCoordinates = float2(0.f);
	float2 positionCoordinates = float2(baseCoordinates.x + m_positionBoxPadding, baseCoordinates.y - m_positionBoxPadding);
	float2 pingCoordinates = float2(baseCoordinates.x + m_backgroundSize.x + m_ItemBoxPadding, baseCoordinates.y - m_ItemBoxPadding);
	float2 depositCoordinates = float2(baseCoordinates.x + m_backgroundSize.x - m_ItemBoxPadding - m_itemBackgroundSize.x, baseCoordinates.y - m_ItemBoxPadding);
	float2 bagCoordinates = float2(depositCoordinates.x - m_ItemBoxPaddingInternal - m_itemBackgroundSize.x, baseCoordinates.y - m_ItemBoxPadding);
	float2 nameCoordinates = float2(positionCoordinates.x + m_positionBackgroundSize.x + m_ItemBoxPaddingInternal, positionCoordinates.y);

	m_player.background->setUIPosition(UIPosition(baseCoordinates, m_backgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_player.text->setUIPosition(UIPosition(nameCoordinates, m_nameTextBoxSize, HorAlign::Left, VerAlign::Bottom));

	m_position.background->setUIPosition(UIPosition(positionCoordinates, m_positionBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_position.text->setUIPosition(m_position.background->getUIPosition().getRect());

	m_ping.background->setUIPosition(UIPosition(pingCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_ping.text->setUIPosition(UIRect(m_ping.background->getUIPosition().getRect()).inset(-100));

	m_deposit.background->setUIPosition(UIPosition(depositCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_deposit.text->setUIPosition(UIRect(m_deposit.background->getUIPosition().getRect()).inset(-100));

	m_bag.background->setUIPosition(UIPosition(bagCoordinates, m_itemBackgroundSize, HorAlign::Left, VerAlign::Bottom));
	m_bag.text->setUIPosition(UIRect(m_bag.background->getUIPosition().getRect()).inset(-100));
}

const float2 PlayerInfo::getBackgroundSize()
{
	return m_backgroundSize;
}

const float2 PlayerInfo::getItemSize()
{
	return m_itemBackgroundSize;
}

const float PlayerInfo::getItemPaddingInternal()
{
	return m_ItemBoxPaddingInternal;
}

const float PlayerInfo::getItemPadding()
{
	return m_ItemBoxPadding;
}

void GameInformation::refreshUI()
{
	float xCoord = m_localPlayer.getBackgroundSize().x - m_localPlayer.getItemPadding() - m_localPlayer.getItemSize().x;
	float yCoord = -m_localPlayer.getBackgroundSize().y - m_iconPadding;
	float2 DepositCoordinates = float2(xCoord, yCoord);
	float2 bagCoordinates = float2(xCoord - m_localPlayer.getItemPaddingInternal() - m_localPlayer.getItemSize().x, yCoord);


	if (Controls::controlDown(Controls::SCOREBOARD))
	{
		float up = float(this->getSize() - 1) * (m_localPlayer.getBackgroundSize().y + m_scoreboardPadding);
		bagCoordinates = float2(bagCoordinates.x, bagCoordinates.y - up);
		DepositCoordinates = float2(DepositCoordinates.x, DepositCoordinates.y - up);
		m_bagIcon->setUIPosition(UIPosition(bagCoordinates, m_iconSize, HorAlign::Left, VerAlign::Bottom));
		m_depositIcon->setUIPosition(UIPosition(DepositCoordinates, m_iconSize, HorAlign::Left, VerAlign::Bottom));
	}
	else
	{
		m_bagIcon->setUIPosition(UIPosition(bagCoordinates, m_iconSize, HorAlign::Left, VerAlign::Bottom));
		m_depositIcon->setUIPosition(UIPosition(DepositCoordinates, m_iconSize, HorAlign::Left, VerAlign::Bottom));
	}

	for (int i = 0; i < m_leaderboard.size(); i++)
	{
		PlayerInfo& playerInfo = m_leaderboard.at(i);
		playerInfo.updateScoreboard();
		float yOffset = (m_leaderboard.size() - i - 1) * (playerInfo.getBackgroundSize().y + m_scoreboardPadding);
		playerInfo.setTranslation(0.f, -yOffset);
	}
	m_localPlayer.updateScoreboard();
}

void GameInformation::draw(const D2D1::Matrix3x2F& transform)
{
	if (Controls::controlDown(Controls::SCOREBOARD)) {
		for (int i = 0; i < m_leaderboard.size(); i++) {
			//Draw full leaderboard
			m_leaderboard.at(i).render(transform);
		}
	}
	else {
		//Draw only player
		m_localPlayer.render(transform);
	}
}


GameInformation::GameInformation() noexcept
{
	//m_playerAnditemformat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_itemFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	//m_positionformat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_positionFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_bagIcon = std::make_shared<SVGLoader>(UIPosition(0.0f, 0.0f, m_iconSize.y, m_iconSize.x), L"LeaderboardBag.svg");
	m_depositIcon = std::make_shared<SVGLoader>(UIPosition(0.0f, 0.0f, m_iconSize.y, m_iconSize.x), L"LeaderboardDeposit.svg");
	UINode::addChild(m_bagIcon);
	UINode::addChild(m_depositIcon);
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
	//this->update();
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

	this->refreshUI();
}

void GameInformation::clearEntries()
{
	m_leaderboard.clear();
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
