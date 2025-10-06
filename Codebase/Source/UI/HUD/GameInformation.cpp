#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "Network.h"
#include "Controls.h"
#include "GameInformation.h"
#include "Localization.h"

void PlayerInfo::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_player.background->setUIPosition(UIPosition(float2(), m_backgroundSize * scale, HorAlign::Left, VerAlign::Bottom));
	m_player.background->setRoundness(m_backgroundRoundness * scale);
	m_player.background->setOutlineThickness(m_outlineSize * scale);

	m_player.text->setUIPosition(UIPosition(float2(), m_nameTextBoxSize, HorAlign::Left, VerAlign::Bottom));
	m_player.text->setTranslation(float2(m_positionBoxPadding + m_positionBackgroundSize.x + m_ItemBoxPaddingInternal, -m_positionBoxPadding) * scale);

	m_position.background->setUIPosition(UIPosition(float2(), m_positionBackgroundSize * scale, HorAlign::Left, VerAlign::Bottom));
	m_position.background->setTranslation(float2(m_positionBoxPadding, -m_positionBoxPadding) * scale);
	m_position.background->setRoundness(m_item_roundness * scale);

	m_position.text->setUIPosition(m_position.background->getUIPosition().getRect());

	m_ping.background->setUIPosition(UIPosition(float2(), m_itemBackgroundSize * scale, HorAlign::Left, VerAlign::Bottom));
	m_ping.background->setTranslation(float2(m_backgroundSize.x + m_ItemBoxPadding, -m_ItemBoxPadding) * scale);
	m_ping.background->setRoundness(m_item_roundness * scale);
	m_ping.text->setUIPosition(UIPosition(float2(), m_itemBackgroundSize * scale, HorAlign::Left, VerAlign::Bottom));

	m_deposit.background->setUIPosition(UIPosition(float2(), m_itemBackgroundSize * scale, HorAlign::Left, VerAlign::Bottom));
	m_deposit.background->setTranslation(float2(m_backgroundSize.x - m_ItemBoxPadding - m_itemBackgroundSize.x, -m_ItemBoxPadding) * scale);
	m_deposit.background->setRoundness(m_item_roundness * scale);
	m_deposit.text->setUIPosition(UIPosition(float2(), m_itemBackgroundSize * scale, HorAlign::Left, VerAlign::Bottom));

	m_bag.background->setUIPosition(UIPosition(float2(), m_itemBackgroundSize * scale, HorAlign::Left, VerAlign::Bottom));
	m_bag.background->setTranslation(float2(m_backgroundSize.x - m_ItemBoxPadding - m_itemBackgroundSize.x - m_ItemBoxPaddingInternal - m_itemBackgroundSize.x, -m_ItemBoxPadding) * scale);
	m_bag.background->setRoundness(m_item_roundness * scale);
	m_bag.text->setUIPosition(UIPosition(float2(), m_itemBackgroundSize * scale, HorAlign::Left, VerAlign::Bottom));
}

PlayerInfo::PlayerInfo(
	std::shared_ptr<TextFormat> scoreboardFormat, 
	std::shared_ptr<TextFormat> nameFormat, 
	std::shared_ptr<TextFormat> pingFormat, 
	std::shared_ptr<TextFormat> itemFormat) noexcept
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_player.background = std::make_shared<UIRectangle>();
	m_player.background->setSolidFillColor(UIPalette::GameInformation::Background);
	m_player.background->setSolidOutline(UIPalette::GameInformation::Outline, m_outlineSize);
	m_player.text = std::make_shared<Text>(UIPosition(), nameFormat, Localization::getInstance().getWString(L"ui.common.name"));
	m_player.text->setColor(UIPalette::GameInformation::Text);

	m_position.background = std::make_shared<UIRectangle>();
	m_position.background->setSolidFillColor(UIPalette::GameInformation::ItemBackground);
	m_position.text = std::make_shared<Text>(UIPosition(), scoreboardFormat, Localization::getInstance().getWString(L"ui.position"));
	m_position.text->setColor(UIPalette::GameInformation::Text);

	m_ping.background = std::make_shared<UIRectangle>();
	m_ping.background->setSolidFillColor(UIPalette::GameInformation::ItemBackground);
	m_ping.text = std::make_shared<Text>(UIPosition(), pingFormat, L"ping");
	m_ping.text->setColor(UIPalette::GameInformation::Text);

	m_deposit.background = std::make_shared<UIRectangle>();
	m_deposit.background->setSolidFillColor(UIPalette::GameInformation::ItemBackground);
	m_deposit.text = std::make_shared<Text>(UIPosition(), itemFormat, Localization::getInstance().getWString(L"ui.common.deposit"));
	m_deposit.text->setColor(UIPalette::GameInformation::Text);

	m_bag.background = std::make_shared<UIRectangle>();
	m_bag.background->setSolidFillColor(UIPalette::GameInformation::ItemBackground);
	m_bag.text = std::make_shared<Text>(UIPosition(), itemFormat, Localization::getInstance().getWString(L"ui.bag"));
	m_bag.text->setColor(UIPalette::GameInformation::Text);

	//Set up hierarchy
	m_root->addChild(m_player.background);
	m_player.background->addChild(m_player.text);

	m_player.background->addChild(m_position.background);
	m_position.background->addChild(m_position.text);

	m_player.background->addChild(m_bag.background);
	m_bag.background->addChild(m_bag.text);

	m_player.background->addChild(m_deposit.background);
	m_deposit.background->addChild(m_deposit.text);

	m_player.background->addChild(m_ping.background);
	m_ping.background->addChild(m_ping.text);

	refreshUI();
}

const ClientID PlayerInfo::getID()
{
	return m_id;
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
	}
	else if (position == 2)
	{
		//change color to silver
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
		m_position.text->setColor(UIPalette::GameInformation::Text);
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

const float PlayerInfo::getOutlineSize()
{
	return m_outlineSize;
}

float GameInformation::calculateTranslation(float position) {
	return ((float)m_leaderboard.size() - position) * (m_localPlayer->getBackgroundSize().y + m_scoreboardPadding);
}

int GameInformation::findPositionInLeaderboard(ClientID id)
{
	int position = 0;
	for (int i = 0; i < m_leaderboard.size(); i++) {
		if (m_leaderboard.at(i)->getID() == id)
		{
			position = i;
			break;
		}
	}
	return position;
}

void GameInformation::refreshUI()
{
	float scale = getGlobalScale();
	m_bagIcon->setUIPosition(UIPosition(float2(), m_iconSize * scale, HorAlign::Left, VerAlign::Bottom));
	m_depositIcon->setUIPosition(UIPosition(float2(), m_iconSize * scale, HorAlign::Left, VerAlign::Bottom));
	m_scoreboardPositionFormat->setFontSize(m_positionFontSize * scale);
	m_playerNameFormat->setFontSize(m_playerFontSize * scale);
	m_pingFormat->setFontSize(m_pingFontSize * scale);
	m_itemFormat->setFontSize(m_itemFontSize * scale);
	m_mineralPickupFormat->setFontSize(m_mineralPickupFontSize * scale);

	for (size_t i = 0; i < m_leaderboard.size(); i++)
	{
		m_leaderboard.at(i)->refreshUI();
	}


	// - - - - - - - - - - - - - -

	/*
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
	}*/
}

GameInformation::GameInformation() noexcept
{
	m_root = std::make_shared<UIGroup>();
	m_leaderboardRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_root);
	m_root->addChild(m_leaderboardRoot);

	m_scoreboardPositionFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_positionFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_playerNameFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_playerFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_pingFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_pingFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_itemFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_itemFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_mineralPickupFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_mineralPickupFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);


	m_bagIcon = std::make_shared<SVGLoader>(UIPosition(), L"LeaderboardBag.svg");
	m_depositIcon = std::make_shared<SVGLoader>(UIPosition(), L"LeaderboardDeposit.svg");
	m_root->addChild(m_bagIcon);
	m_root->addChild(m_depositIcon);

	refreshUI();
}

void GameInformation::update(float dt) {
	float scale = getGlobalScale();
	float depositIconX = m_localPlayer->getBackgroundSize().x - m_localPlayer->getItemPadding() - m_localPlayer->getItemSize().x;
	float bagIconX = depositIconX - m_localPlayer->getItemPaddingInternal() - m_localPlayer->getItemSize().x;
	float iconY = calculateTranslation((float)m_leaderboard.size()) - m_localPlayer->getBackgroundSize().y - (m_localPlayer->getOutlineSize() * 0.5f);

	if (Controls::controlDown(Controls::SCOREBOARD)) {
		m_leaderboardRoot->setVisibility(true);
		for (size_t i = 0; i < m_leaderboard.size(); i++)
		{
			m_leaderboard.at(i)->setTranslation(float2(0.0f, -calculateTranslation((float)m_leaderboard.at(i)->getLeaderboardPosition())) * scale);
		}
		iconY = -(calculateTranslation((float)m_leaderboard.at(0)->getLeaderboardPosition()) + m_localPlayer->getBackgroundSize().y + (m_localPlayer->getOutlineSize() * 0.5f));
		m_bagIcon->setTranslation(float2(bagIconX, iconY) * scale);
		m_depositIcon->setTranslation(float2(depositIconX, iconY) * scale);
	}
	else {
		m_leaderboardRoot->setVisibility(false);
		float depositIconX = m_localPlayer->getBackgroundSize().x - m_localPlayer->getItemPadding() - m_localPlayer->getItemSize().x;
		float bagIconX = depositIconX - m_localPlayer->getItemPaddingInternal() - m_localPlayer->getItemSize().x;

		m_localPlayer->setTranslation(float2(0.0f, calculateTranslation((float)m_leaderboard.size())) * scale);
		m_bagIcon->setTranslation(float2(bagIconX, iconY) * scale);
		m_depositIcon->setTranslation(float2(depositIconX, iconY) * scale);
	}
}

void GameInformation::updateLeaderboard(int i, ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping)
{
	m_leaderboard.at(i)->updateID(id);
	m_leaderboard.at(i)->updatePosition(leaderboardPosition + 1);
	m_leaderboard.at(i)->updateName(name);
	m_leaderboard.at(i)->updateBag(bag);
	m_leaderboard.at(i)->updateDeposit(deposit);
	m_leaderboard.at(i)->updatePlayerColor(color);
	m_leaderboard.at(i)->updatePing(ping);
}

// gets called at the start of the game only
void GameInformation::createPlayerEntry(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping)
{
	int positon = (int)m_leaderboard.size();
	m_leaderboard.push_back(std::make_shared<PlayerInfo>(m_scoreboardPositionFormat, m_playerNameFormat, m_pingFormat, m_itemFormat));
	m_leaderboardRoot->addChild(m_leaderboard.at(positon));

	m_leaderboard.at(positon)->updateID(id);
	m_leaderboard.at(positon)->updatePosition(leaderboardPosition + 1);
	m_leaderboard.at(positon)->updateName(name);
	m_leaderboard.at(positon)->updateBag(bag);
	m_leaderboard.at(positon)->updateDeposit(deposit);
	m_leaderboard.at(positon)->updatePlayerColor(color);
	m_leaderboard.at(positon)->updatePing(ping);
	m_leaderboard.at(positon)->setIsRootParent();

	if (id == Network::getInstance()->getClientId()) {
		m_localPlayer = m_leaderboard.at(positon);
		m_root->addChild(m_localPlayer);
	}
	std::cout << "Created player entry for ID: " << id << "\n";
	std::cout << "Total entries: " << m_leaderboard.size() << "\n";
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
