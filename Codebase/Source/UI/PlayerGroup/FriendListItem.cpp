#include "pch.h"
#include "FriendListItem.h"

FriendListItem::FriendListItem(std::shared_ptr<FriendInfo> friendInfo, UIPosition position)
{
	m_steamId = friendInfo->getSteamId();
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_friendInfo = friendInfo;

	m_buttonFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_buttonFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_nameFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_nameFontSize, DWRITE_TEXT_ALIGNMENT_JUSTIFIED, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
	m_statusFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_statusFontSize, DWRITE_TEXT_ALIGNMENT_JUSTIFIED, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

	m_background = std::make_shared<UIRectangle>();
	m_background->setSolidFillColor(UIPalette::Group::FriendBackground);
	m_root->addChild(m_background);

	// Friend Icon
	m_avatar = std::make_shared<Image>();
	const bool loadedAvatar = friendInfo->loadFriendAvatar(m_avatar);
	m_avatar->setVisibility(loadedAvatar);
	m_background->addChild(m_avatar);

	m_icon = std::make_shared<SVGLoader>(UIPosition(), L"Group_TempFriendIcon.svg");
	m_icon->setVisibility(!loadedAvatar);
	m_background->addChild(m_icon);

	m_name = std::make_shared<Text>(UIPosition(), m_nameFormat, friendInfo->getName());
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

	m_inviteSent = std::make_shared<SVGLoader>(UIPosition(), L"Invite_Sent.svg");
	m_background->addChild(m_inviteSent);
	m_inviteSent->setVisibility(false);

	m_kick = std::make_shared<UIButton>();
	m_kick->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_kick->setText(m_buttonFormat, L"-");
	m_kick->setVisibility(false);
	m_background->addChild(m_kick);

	if (!m_friendInfo->isOnline()) {
		setStatus(Offline);
	}
	else
	{
		setStatus(Online);
	}

	setUIPosition(position);
}

void FriendListItem::setStatus(Status status)
{
	switch (status)
	{
	case Online:
		m_state = Online;
		m_status->setText(L"ONLINE");
		m_name->setColor(UIPalette::Group::InGroup);
		m_status->setColor(UIPalette::Group::Online);
		m_invite->setVisibility(true);
		m_inviteSent->setVisibility(false);
		m_kick->setVisibility(false);
		break;
	case Invited:
		m_state = Invited;
		m_status->setText(L"INVITED");
		m_name->setColor(UIPalette::Group::InGroup);
		m_status->setColor(UIPalette::Group::Invited);
		m_invite->setVisibility(false);
		m_inviteSent->setVisibility(true);
		m_kick->setVisibility(false);
		break;
	case Offline:
		m_state = Offline;
		m_status->setText(L"OFFLINE");
		m_name->setColor(UIPalette::Group::Offline);
		m_status->setColor(UIPalette::Group::Offline);
		m_invite->setVisibility(false);
		m_inviteSent->setVisibility(false);
		m_kick->setVisibility(false);
		break;
	case InGroup:
		m_state = InGroup;
		m_status->setText(L"IN GROUP");
		m_name->setColor(UIPalette::Group::InGroup);
		m_status->setColor(UIPalette::Group::InGroup);
		m_invite->setVisibility(false);
		m_inviteSent->setVisibility(false);
		m_kick->setVisibility(false);
		break;
	case InGame:
		m_state = InGame;
		//m_status->setText(Localization::getInstance().getWString(L"ui.group.in_game"));
		//m_status->setColor(UIPalette::Group::InGame);
		//m_invite->setVisibility(false);
		//m_inviteSent->setVisibility(false);
		break;
	default:
		break;
	}
}

FriendListItem::Status FriendListItem::getStatus() const
{
	return m_state;
}

void FriendListItem::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();

	m_nameFormat->setFontSize(m_nameFontSize * scale);
	m_statusFormat->setFontSize(m_statusFontSize * scale);
	m_buttonFormat->setFontSize(m_buttonFontSize * scale);

	m_background->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_blockSize * scale, HorAlign::Right, VerAlign::Bottom));
	m_background->setRoundness(m_roundness * scale);
	//m_background->setTranslation(float2(-50.0f, -500.0f));
	m_background->setTranslation(position);

	m_icon->setUIPosition(UIPosition(float2(-m_blockSize.x + m_blockSize.y, 0.0f) * scale, float2(m_blockSize.y, m_blockSize.y) * scale, HorAlign::Right, VerAlign::Bottom));

	m_avatar->setUIPosition(UIPosition(float2(-m_blockSize.x + m_blockSize.y, 0.0f) * scale, float2(m_blockSize.y, m_blockSize.y) * scale, HorAlign::Right, VerAlign::Bottom));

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

	m_inviteSent->setUIPosition(UIPosition(float2(-m_buttonPadding - m_buttonSize * 0.5f, -m_buttonPadding - (m_buttonSize + m_buttonShadow) * 0.5f) * scale, m_inviteSVGSize * scale, HorAlign::Center, VerAlign::Center));

	m_kick->setEdgeRoundess(m_buttonRoundness * scale);
	m_kick->setShadowOffset(m_buttonShadow * scale);
	m_kick->setText(m_buttonFormat, L"-");
	m_kick->setTextIndentation(m_buttonIndent * scale, m_buttonIndent * scale, m_buttonIndent * scale, m_buttonIndent * scale);
	m_kick->setUIPosition(UIPosition(float2(-m_buttonPadding, -m_buttonPadding - m_buttonShadow) * scale, float2(m_buttonSize, m_buttonSize) * scale, HorAlign::Right, VerAlign::Bottom));
	m_kick->init();

}

void FriendListItem::update(float dt) {

	if (!m_friendInfo->isOnline()) {
		setStatus(Offline);
	}
	else {
		//So we do not overwrite other states
		if (getStatus() == Offline)
		{
			setStatus(Online);
		}

		//Invite button
		if (m_invite->isVisible()) {
			m_invite->updateInteraction(dt);
			if (m_invite->isPressed() && m_invite->checkPlayingAnimation() == false) {
				// Invite player to group here
				LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
				if (!groupInfo.isInGroup) {
					Network::getInstance()->getLobbyManager().createGroupLobby();
				}
				setStatus(Invited);
				m_invited = true;
				m_invite->setPressed(false);
			}
			else if (m_invite->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
				m_invite->setPressed(true);
			}
		}

		//Player is invited, waiting response
		if (m_invited && m_inviteSent->isVisible()) {
			//Logic for resending invite if player doesn't respond(?)
			if (m_inviteSent->checkMouseIntersection()) {
				m_invite->setVisibility(true);
			}
			else {
				m_invite->setVisibility(false);
			}

			LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
			if (groupInfo.isInGroup)
			{
				Network::getInstance()->getLobbyManager().inviteToGroupLobby(m_steamId);
				//if accepted and in group
				setStatus(InGroup);
				m_inGroup = true;
				m_invited = false;
			}
		}

		//Player is in group, if host show kick button
		if (m_kick->isVisible()) {
			m_kick->updateInteraction(dt);
			if (m_kick->isPressed() && m_kick->checkPlayingAnimation() == false) {
				// Kick player from group here
				//Network::getInstance()->getLobbyManager().kickFromGroupLobby(m_steamId);
				setStatus(Online);
				m_kicked = false;
				m_inGroup = false;
			}
			else if (m_kick->isHovered() && Controls::controlReleased(Controls::CONFIRM) && m_inGroup) {
				m_kicked = true;
				m_kick->setPressed(true);
			}
		}
	}
}

void FriendListItem::toggleKickButton(bool visible)
{
	m_kick->setVisibility(visible);
}

bool FriendListItem::kickButtonPressed() const
{
	return m_kicked;
}

bool FriendListItem::inviteButtonPressed() const
{
	return m_invited;
}

bool FriendListItem::inGroup() const
{
	return m_inGroup;
}

CSteamID FriendListItem::getSteamId() const {
	return m_steamId;
}
