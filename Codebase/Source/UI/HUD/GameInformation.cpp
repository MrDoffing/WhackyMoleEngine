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

	m_player.text->setUIPosition(UIPosition(float2(), m_nameTextBoxSize * scale, HorAlign::Left, VerAlign::Bottom));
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
	//Because we do not fetch it atm
	m_ping.background->setVisibility(false);
	m_ping.text->setVisibility(false);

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
	float scale = getGlobalScale();
	m_player.background->setSolidOutline(color, m_outlineSize * scale);
	m_player.text->setColor(color);
}

void PlayerInfo::updatePing(int ping)
{
	std::wstring pingText = std::to_wstring(ping);
	std::wstring msText = L"ms";
	m_ping.text->setText(pingText + L" " + msText);
}

void PlayerInfo::setFormat(std::shared_ptr<TextFormat> scoreboardFormat, std::shared_ptr<TextFormat> nameFormat, std::shared_ptr<TextFormat> pingFormat, std::shared_ptr<TextFormat> itemFormat)
{
	m_position.text->setFormat(scoreboardFormat);
	m_player.text->setFormat(nameFormat);
	m_ping.text->setFormat(pingFormat);
	m_bag.text->setFormat(itemFormat);
	m_deposit.text->setFormat(itemFormat);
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
		m_leaderboard.at(i)->setFormat(m_scoreboardPositionFormat, m_playerNameFormat, m_pingFormat, m_itemFormat);
		m_leaderboard.at(i)->refreshUI();
	}
	m_localPlayer->setFormat(m_scoreboardPositionFormat, m_playerNameFormat, m_pingFormat, m_itemFormat);
	m_localPlayer->refreshUI();
}

GameInformation::GameInformation() noexcept
{
	m_root = std::make_shared<UIGroup>();
	m_leaderboardRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_root);
	m_root->addChild(m_leaderboardRoot);

	m_scoreboardPositionFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_positionFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_playerNameFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_playerFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_pingFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_pingFontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_itemFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_itemFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_mineralPickupFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_mineralPickupFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);


	m_bagIcon = std::make_shared<SVGLoader>(UIPosition(), L"LeaderboardBag.svg");
	m_depositIcon = std::make_shared<SVGLoader>(UIPosition(), L"LeaderboardDeposit.svg");

	m_leaderboardInput = std::make_shared<keyIcon>(float2(0.0f, 0.0f), keyIcon::ButtonSize::MEDIUM, Controls::ControlFunction::SCOREBOARD, ConsoleType::DYNAMIC);
	m_localPlayer = std::make_shared<PlayerInfo>(m_scoreboardPositionFormat, m_playerNameFormat, m_pingFormat, m_itemFormat);
	m_localPlayer->setIsRootParent();
	
	m_root->addChild(m_bagIcon);
	m_root->addChild(m_depositIcon);
	m_root->addChild(m_leaderboardInput);
	m_root->addChild(m_localPlayer);
	refreshUI();
}

void GameInformation::update(float dt) {
	float scale = getGlobalScale();
	float depositIconX = m_localPlayer->getBackgroundSize().x - m_localPlayer->getItemPadding() - m_localPlayer->getItemSize().x;
	float bagIconX = depositIconX - m_localPlayer->getItemPaddingInternal() - m_localPlayer->getItemSize().x;
	float iconY = calculateTranslation((float)m_leaderboard.size()) - m_localPlayer->getBackgroundSize().y - (m_localPlayer->getOutlineSize() * 0.5f);

	m_leaderboardInput->updateKey();

	if (Controls::controlDown(Controls::SCOREBOARD)) {
		m_leaderboardRoot->setVisibility(true);
		m_localPlayer->setVisibility(false);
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
		m_localPlayer->setVisibility(true);
		float depositIconX = m_localPlayer->getBackgroundSize().x - m_localPlayer->getItemPadding() - m_localPlayer->getItemSize().x;
		float bagIconX = depositIconX - m_localPlayer->getItemPaddingInternal() - m_localPlayer->getItemSize().x;

		m_localPlayer->setTranslation(float2(0.0f, calculateTranslation((float)m_leaderboard.size())) * scale);
		m_bagIcon->setTranslation(float2(bagIconX, iconY) * scale);
		m_depositIcon->setTranslation(float2(depositIconX, iconY) * scale);
	}

	if (m_leaderboard.size() > 1) {
		m_leaderboardInput->setVisibility(true);
	}
	else {
		m_leaderboardInput->setVisibility(false);
	}

	if (m_localPlayer) {
		m_leaderboardInput->setTranslation(float2(m_localPlayer->getBackgroundSize().x + 20.0f + (m_leaderboardInput->getIconSize().x * 0.5f), -(m_localPlayer->getBackgroundSize().y * 0.5f) + (m_leaderboardInput->getIconSize().y * 0.5f)) * scale);
		m_leaderboardInput->setScale(scale);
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

	if (id == Network::getInstance()->getClientId()) {
		m_localPlayer->updateID(id);
		m_localPlayer->updatePosition(leaderboardPosition + 1);
		m_localPlayer->updateName(name);
		m_localPlayer->updateBag(bag);
		m_localPlayer->updateDeposit(deposit);
		m_localPlayer->updatePlayerColor(color);
		m_localPlayer->updatePing(ping);
	}
}

void GameInformation::createPlayerEntry()
{
	m_leaderboard.push_back(std::make_shared<PlayerInfo>(m_scoreboardPositionFormat, m_playerNameFormat, m_pingFormat, m_itemFormat));
	m_leaderboardRoot->addChild(m_leaderboard.back());
	m_leaderboard.back()->setIsRootParent();
}

void GameInformation::clearEntries()
{
	for (size_t i = 0; i < m_leaderboard.size(); i++)
		m_leaderboardRoot->removeChild(m_leaderboard[i]);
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
