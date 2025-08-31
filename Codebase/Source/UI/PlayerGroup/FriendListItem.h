#pragma once
#include "FriendInfo.h"
#include "_UIWidgets.h"

class FriendListItem : public UIComponent
{
private:
	const float2 m_buttonSize = float2(50.0f, 40.0f);
	const Color m_textOnlineColor = Color(1.0f, 1.0f, 1.0f);
	//const Color m_textOfflineColor = Color(0.7f, 0.7f, 0.7f);
	const float m_updateOnlineStatusInterval = 2.0f;

	std::shared_ptr<UIGroup> m_group;
	std::shared_ptr<Text> m_friendName;
	std::shared_ptr<UIButton> m_inviteButton;
	CSteamID m_steamId;
	bool m_invite = false;

public:
	FriendListItem(std::shared_ptr<FriendInfo> friendInfo, UIPosition position)
	{
		m_steamId = friendInfo->getSteamId();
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

		m_group = std::make_shared<UIGroup>();
		UINode::addChild(m_group);
		m_group->addChild(m_friendName);
		m_group->addChild(m_inviteButton);
	}

	void update(double dt)
	{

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
			m_invite = true;
		}

		if (m_invite)
		{
			LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
			if (groupInfo.isInGroup)
			{
				Network::getInstance()->getLobbyManager().inviteToGroupLobby(m_steamId);
				m_invite = false;
			}
		}

	}

	CSteamID getSteamId() const
	{
		return m_steamId;
	}

};

