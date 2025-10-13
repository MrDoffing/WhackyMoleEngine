#include "pch.h"
#include "FriendListItem.h"

FriendListItem::FriendListItem(std::shared_ptr<FriendInfo> friendInfo, UIPosition position)
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	// - - - - - - - - - 

	//m_steamId = friendInfo->getSteamId();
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
}

void FriendListItem::refreshUI()
{
}

void FriendListItem::update(float dt) {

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

}

CSteamID FriendListItem::getSteamId() const {
	return m_steamId;
}
