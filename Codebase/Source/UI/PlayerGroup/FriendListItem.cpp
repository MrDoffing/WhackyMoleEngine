#include "pch.h"
#include "FriendListItem.h"

FriendListItem::FriendListItem(std::shared_ptr<FriendInfo> friendInfo, UIPosition position)
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_buttonFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_buttonFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_nameFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_nameFontSize, DWRITE_TEXT_ALIGNMENT_JUSTIFIED, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
	m_statusFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_statusFontSize, DWRITE_TEXT_ALIGNMENT_JUSTIFIED, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

	m_background = std::make_shared<UIRectangle>();
	m_background->setSolidFillColor(UIPalette::Group::FriendBackground);
	m_root->addChild(m_background);

	// Friend Icon
	m_icon = std::make_shared<UIRectangle>();
	m_icon->setSolidFillColor(UIPalette::Group::Strip);
	m_background->addChild(m_icon);

	m_name = std::make_shared<Text>(UIPosition(), m_nameFormat, L"Pumpkinsteph");
	m_name->setColor(UIPalette::Group::InGroup);
	m_background->addChild(m_name);

	m_status = std::make_shared<Text>(UIPosition(), m_statusFormat, L"ONLINE");
	m_status->setColor(UIPalette::Group::Online);
	m_background->addChild(m_status);

	m_invite = std::make_shared<UIButton>();
	m_invite->setColor(UIPalette::Button::Invite::Base, UIPalette::Button::Invite::Shadow, UIPalette::Button::Invite::Text);
	m_invite->setText(m_buttonFormat, L"+");
	m_invite->setVisibility(false);
	m_background->addChild(m_invite);

	//m_inviteSent = std::make_shared<SVGLoader>(UIPosition(), L"");
	//m_background->addChild(m_inviteSent);
	//m_inviteSent->setVisibility(false);

	m_kick = std::make_shared<UIButton>();
	m_kick->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_kick->setText(m_buttonFormat, L"-");
	m_kick->setVisibility(true);
	m_background->addChild(m_kick);

	refreshUI();

	// - - - - - - - - - 

	//m_steamId = friendInfo->getSteamId();
	/*
	setUIPosition(position);

	UIPosition inviteButtonPosition = UIPosition(
		float2(position.getWidth() - m_buttonSize.x, 0.0f),
		m_buttonSize,
		HorAlign::Left, VerAlign::Top
	);
	m_inviteButton = std::make_shared<UIButton>(inviteButtonPosition);
	m_inviteButton->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"+"
	);
	m_inviteButton->setEdgeRoundess(8.0f);
	m_inviteButton->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_inviteButton->setShadowOffset(5.0f);
	m_inviteButton->init();

	m_friendName = std::make_shared<Text>(
		UIPosition(
			float2(),
			float2(position.getWidth() - m_buttonSize.x, position.getHeight()),
			HorAlign::Left, VerAlign::Top
		),
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		friendInfo->getName()
	);
	m_friendName->setColor(m_textOnlineColor);
	m_friendName->setLineBreakFormat(LineBreakFormat::Truncating);

	m_root->addChild(m_friendName);
	m_root->addChild(m_inviteButton);
	*/
}

void FriendListItem::setStatus(Status status)
{
	switch (status)
	{
	case Online:
		m_status->setText(L"ONLINE");
		m_status->setColor(UIPalette::Group::Online);
		m_invite->setVisibility(true);
		m_inviteSent->setVisibility(false);
		m_kick->setVisibility(false);
		break;
	case Invited:
		m_status->setText(L"INVITED");
		m_status->setColor(UIPalette::Group::Invited);
		m_invite->setVisibility(false);
		m_inviteSent->setVisibility(true);
		m_kick->setVisibility(false);
		break;
	case Offline:
		m_status->setText(L"OFFLINE");
		m_status->setColor(UIPalette::Group::Offline);
		m_invite->setVisibility(false);
		m_inviteSent->setVisibility(false);
		m_kick->setVisibility(false);
		break;
	case InGroup:
		m_status->setText(L"IN GROUP");
		m_status->setColor(UIPalette::Group::InGroup);
		m_invite->setVisibility(false);
		m_inviteSent->setVisibility(false);
		m_kick->setVisibility(true);
		break;
	case InGame:
		//m_status->setText(Localization::getInstance().getWString(L"ui.group.in_game"));
		//m_status->setColor(UIPalette::Group::InGame);
		//m_invite->setVisibility(false);
		//m_inviteSent->setVisibility(false);
		break;
	default:
		break;
	}
}

void FriendListItem::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_nameFormat->setFontSize(m_nameFontSize * scale);
	m_statusFormat->setFontSize(m_statusFontSize * scale);
	m_buttonFormat->setFontSize(m_buttonFontSize * scale);

	m_background->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_blockSize * scale, HorAlign::Right, VerAlign::Bottom));
	m_background->setRoundness(m_roundness * scale);
	m_background->setTranslation(float2(-50.0f, -500.0f));

	m_icon->setUIPosition(UIPosition(float2(-m_blockSize.x + m_blockSize.y, 0.0f) * scale, float2(m_blockSize.y, m_blockSize.y) * scale, HorAlign::Right, VerAlign::Bottom));

	m_name->setFormat(m_nameFormat);
	m_name->setUIPosition(UIPosition(float2(-m_blockSize.x + m_blockSize.y + m_textPadding, -m_blockSize.y + m_textPadding) * scale, 
		float2(m_blockSize.x - m_blockSize.y - m_buttonPadding - m_buttonSize - m_buttonPadding - m_textPadding, (m_blockSize.y - (m_textPadding * 3.0f)) * 0.5f) * scale,
		HorAlign::Left, VerAlign::Top));
	m_name->setLineBreakFormat(LineBreakFormat::Truncating);

	m_status->setFormat(m_statusFormat);
	m_status->setUIPosition(UIPosition(float2(-m_blockSize.x + m_blockSize.y + m_textPadding, -m_textPadding) * scale, 
		float2(m_blockSize.x - m_blockSize.y - m_buttonPadding - m_buttonSize - m_buttonPadding - m_textPadding, (m_blockSize.y - (m_textPadding * 3.0f)) * 0.5f) * scale,
		HorAlign::Left, VerAlign::Bottom));

	m_invite->setEdgeRoundess(m_buttonRoundness * scale);
	m_invite->setShadowOffset(m_buttonShadow * scale);
	m_invite->setText(m_buttonFormat, L"+");
	m_invite->setTextIndentation(m_buttonIndent * scale, m_buttonIndent * scale, m_buttonIndent * scale, m_buttonIndent * scale);
	m_invite->setUIPosition(UIPosition(float2(-m_buttonPadding, -m_buttonPadding - m_buttonShadow) * scale, float2(m_buttonSize, m_buttonSize) * scale, HorAlign::Right, VerAlign::Bottom));
	m_invite->init();

	m_kick->setEdgeRoundess(m_buttonRoundness * scale);
	m_kick->setShadowOffset(m_buttonShadow * scale);
	m_kick->setText(m_buttonFormat, L"-");
	m_kick->setTextIndentation(m_buttonIndent * scale, m_buttonIndent * scale, m_buttonIndent * scale, m_buttonIndent * scale);
	m_kick->setUIPosition(UIPosition(float2(-m_buttonPadding, -m_buttonPadding - m_buttonShadow) * scale, float2(m_buttonSize, m_buttonSize) * scale, HorAlign::Right, VerAlign::Bottom));
	m_kick->init();

}

void FriendListItem::update(float dt) {

	if (m_invite->isVisible()) {
		m_invite->updateInteraction(dt);
	}

	if (m_kick->isVisible()) {
		m_kick->updateInteraction(dt);
	}

	/*
	m_inviteButton->updateInteraction(dt);

	if (m_inviteButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT))
	{
		m_inviteButton->setPressed(true);
	}
	else
	{
		m_inviteButton->setPressed(false);
	}

	if (m_inviteButton->isPressed())
	{
		LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
		if (!groupInfo.isInGroup)
			Network::getInstance()->getLobbyManager().createGroupLobby();
		m_invited = true;
	}

	if (m_invited)
	{
		LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
		if (groupInfo.isInGroup)
		{
			Network::getInstance()->getLobbyManager().inviteToGroupLobby(m_steamId);
			m_invited = false;
		}
	}
	*/
}

void FriendListItem::toggleKickButton(bool visible)
{
	m_kick->setVisibility(visible);
}

CSteamID FriendListItem::getSteamId() const {
	return m_steamId;
}
