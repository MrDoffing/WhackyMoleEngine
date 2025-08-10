#include "pch.h"
#include "GroupMatchmakingWidget.h"
#include "Network.h"


class FriendListItem : public UIComponent
{
private:
	const float2 m_buttonSize = float2(50.0f, 40.0f);
	const Color m_textOnlineColor = Color(1.0f, 1.0f, 1.0f);
	const Color m_textOfflineColor = Color(0.7f, 0.7f, 0.7f);
	const float m_updateOnlineStatusInterval = 2.0f;

	std::shared_ptr<UIGroup> m_group;
	std::shared_ptr<Text> m_friendName;
	std::shared_ptr<UIButton> m_inviteButton;
	CSteamID m_friendSteamId;
	bool m_isPlayingSameGame = false;

	float m_currentTime = 0.0f;

public:
	FriendListItem(CSteamID steamIdForFriend, GridPosition gridPosition)
	{
		m_friendSteamId = steamIdForFriend;
		setGridPosition(gridPosition);

		FriendGameInfo_t gameInfo;
		SteamFriends()->GetFriendGamePlayed(m_friendSteamId, &gameInfo);
		m_isPlayingSameGame = (gameInfo.m_gameID == CGameID(SteamUtils()->GetAppID()));

		GridPosition inviteButtonPosition = GridPosition(
			float2(gridPosition.getAbsolutePosition().m_width - m_buttonSize.x, 0.0f),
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

		if (!m_isPlayingSameGame) {
			m_inviteButton->setVisibility(false);
		}

		const std::string name = SteamFriends()->GetFriendPersonaName(m_friendSteamId);
		m_friendName = std::make_shared<Text>(
			GridPosition(
				float2(),
				float2(gridPosition.getAbsolutePosition().m_width - m_buttonSize.x, gridPosition.getAbsolutePosition().m_height),
				HorAlign::Left, VerAlign::Top
			),
			UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			str2wstr(name)
		);
		m_friendName->setLineBreakFormat(LineBreakFormat::Truncating);
		if (m_isPlayingSameGame) {
			m_friendName->setColor(m_textOnlineColor);
		}
		else {
			m_friendName->setColor(m_textOfflineColor);
		}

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
			if (groupInfo.members.size() == 0)
				Network::getInstance()->getLobbyManager().createGroupLobby();
			Network::getInstance()->getLobbyManager().inviteToGroupLobby(m_friendSteamId);
		}
		
		m_currentTime += dt;
		if (m_currentTime >= m_updateOnlineStatusInterval)
		{
			m_currentTime = 0.0f;

			FriendGameInfo_t gameInfo;
			SteamFriends()->GetFriendGamePlayed(m_friendSteamId, &gameInfo);
			m_isPlayingSameGame = (gameInfo.m_gameID == CGameID(SteamUtils()->GetAppID()));

			if (m_isPlayingSameGame)
			{
				m_inviteButton->setVisibility(true);
				m_friendName->setColor(m_textOnlineColor);
			}
			else
			{
				m_inviteButton->setVisibility(false);
				m_friendName->setColor(m_textOfflineColor);
			}
		}

	}
};






GroupMatchmakingWidget::GroupMatchmakingWidget(GRID_X gridX, GRID_Y gridY, GRID_POSITION_TYPE gridPositionType)
{
	GridPosition gridPosition = GridPosition(
		gridX, gridY,
		m_buttonSize.x, m_buttonSize.y,
		gridPositionType
	);


	m_button = std::make_shared<UIButton>(gridPosition);
	m_button->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), 
		L"Group"
	);
	m_button->setShadowOffset(5.0f);
	m_button->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_button->setEdgeRoundess(8.f);
	m_button->init();

	GridPosition groupWindowPosition = GridPosition(
		gridPosition.getAbsolutePosition().m_right - m_groupWindowOffset.x - m_groupWindowSize.x,
		gridPosition.getAbsolutePosition().m_top - m_groupWindowOffset.y - m_groupWindowSize.y,
		gridPosition.getAbsolutePosition().m_right,
		gridPosition.getAbsolutePosition().m_top - m_groupWindowOffset.y
	);

	m_groupWindow = std::make_shared<UIRectangle>(groupWindowPosition);
	m_groupWindow->setSolidFillColor(UIPalette::Purple);
	m_groupWindow->setSolidOutline(UIPalette::CarrotOrange, 8.0f);
	m_groupWindow->setRoundness(5.0f);
	m_groupWindow->setVisibility(false);

	/*
	GridPosition togglBackgroundPosition = GridPosition(
		float2(
			(backgroundPosition.getAbsolutePosition().m_left + backgroundPosition.getAbsolutePosition().m_right) / 2.0f,
			backgroundPosition.getAbsolutePosition().m_top + 45.0f
		),
		m_togleBackgroundSize,
		HorAlign::Center, VerAlign::Center
	);
	m_togglBackground = std::make_shared<UIRectangle>(togglBackgroundPosition);
	m_togglBackground->setRoundness(10.0f);
	m_togglBackground->setSolidFillColor(UIPalette::DarkPurple);
	m_togglBackground->setVisibility(false);
	*/

	GridPosition togglButtonPosition = GridPosition(
		float2(
			(groupWindowPosition.getAbsolutePosition().m_left + groupWindowPosition.getAbsolutePosition().m_right) / 2.0f,
			groupWindowPosition.getAbsolutePosition().m_top + 45.0f
		),
		m_togglButtonSize,
		HorAlign::Center, VerAlign::Center
	);
	m_togglButton = std::make_shared<UIButton>(togglButtonPosition);
	m_togglButton->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"Friends/Group"
	);
	m_togglButton->setShadowOffset(5.0f);
	m_togglButton->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_togglButton->setEdgeRoundess(8.f);
	m_togglButton->init();
	m_togglButton->setVisibility(false);


	GridPosition friendListPosition = GridPosition(
		groupWindowPosition.getAbsolutePosition().m_left + 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + 10.0f + m_togglButtonSize.y / 2.0f,
		groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
		groupWindowPosition.getAbsolutePosition().m_bottom - 10.0f
	);
	m_friendList = std::make_shared<ScrollableList>(friendListPosition);
	m_friendList->setItemPadding(15);
	m_friendList->setEdgePadding(0, 0, 15, 15);
	m_friendList->setVisibility(false);

	GridPosition leaveGroupButtonPosition = GridPosition(
		groupWindowPosition.getAbsolutePosition().m_right - m_leaveGroupButtonSize.x - 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + 10.0f + m_togglButtonSize.y / 2.0f,
		groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + m_togglButtonSize.y / 2.0f + m_leaveGroupButtonSize.y
	);
	m_leaveGroupButton = std::make_shared<UIButton>(leaveGroupButtonPosition);
	m_leaveGroupButton->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"Leave"
	);
	m_leaveGroupButton->setShadowOffset(5.0f);
	m_leaveGroupButton->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_leaveGroupButton->setEdgeRoundess(8.f);
	m_leaveGroupButton->init();
	m_leaveGroupButton->setVisibility(false);

	GridPosition numberOfGroupMembersPosition = GridPosition(
		groupWindowPosition.getAbsolutePosition().m_left + 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + 10.0f + m_togglButtonSize.y / 2.0f,
		groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + m_togglButtonSize.y / 2.0f + 50.0f
	);
	m_numberOfGroupMembers = std::make_shared<Text>(
		numberOfGroupMembersPosition,
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"Group: 0/8"
	);
	m_numberOfGroupMembers->setColor(UIPalette::V2::Orange);
	m_numberOfGroupMembers->setVisibility(false);

	for (int i = 0; i < 8; i++)
	{
		std::shared_ptr<Text> groupMember = std::make_shared<Text>(
			GridPosition(
				groupWindowPosition.getAbsolutePosition().m_left + 10.0f,
				numberOfGroupMembersPosition.getAbsolutePosition().m_bottom + 10.0f,
				groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
				numberOfGroupMembersPosition.getAbsolutePosition().m_bottom + 100.0f * (i + 1)
			),
			UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			L""
		);
		groupMember->setLineBreakFormat(LineBreakFormat::Truncating);
		groupMember->setVisibility(false);
		m_groupMembers.push_back(groupMember);
	}

	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);
	m_UIRoot->addChild(m_groupWindow);
	m_UIRoot->addChild(m_button);
	//m_UIRoot->addChild(m_togglBackground);
	m_UIRoot->addChild(m_togglButton);
	m_UIRoot->addChild(m_friendList);
	m_UIRoot->addChild(m_leaveGroupButton);
	m_UIRoot->addChild(m_numberOfGroupMembers);

	for (int i = 0; i < m_groupMembers.size(); i++)
	{
		m_UIRoot->addChild(m_groupMembers[i]);
	}
}



void GroupMatchmakingWidget::update(double dt)
{
	m_button->updateInteraction(dt);
	if (m_button->checkMouseIntersection() && IO::mousePressed(IO::LEFT))
	{
		m_button->setPressed(true);
	}
	else
	{
		m_button->setPressed(false);
	}

	if (m_button->isPressed())
	{
		m_groupWindow->setVisibility(!m_groupWindow->isVisible());
		m_togglButton->setVisibility(!m_togglButton->isVisible());
		m_friendList->setVisibility(m_isFriendListOpen && m_groupWindow->isVisible());
		m_leaveGroupButton->setVisibility(!m_isFriendListOpen && m_groupWindow->isVisible());
		m_numberOfGroupMembers->setVisibility(!m_isFriendListOpen && m_groupWindow->isVisible());
		for (int i = 0; i < m_groupMembers.size(); i++)
		{
			m_groupMembers[i]->setVisibility(!m_isFriendListOpen && m_groupWindow->isVisible());
		}
	}

	m_leaveGroupButton->updateInteraction(dt);
	if (m_leaveGroupButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT))
	{
		m_leaveGroupButton->setPressed(true);
	}
	else
	{
		m_leaveGroupButton->setPressed(false);
	}

	if (m_groupWindow->isVisible())
	{
		if (m_togglButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT))
		{
			m_togglButton->setPressed(true);
		}
		else
		{
			m_togglButton->setPressed(false);
		}

		if (m_togglButton->isPressed())
		{
			m_isFriendListOpen = !m_isFriendListOpen;
			m_friendList->setVisibility(m_isFriendListOpen && m_groupWindow->isVisible());
			m_leaveGroupButton->setVisibility(!m_isFriendListOpen && m_groupWindow->isVisible());
			m_numberOfGroupMembers->setVisibility(!m_isFriendListOpen && m_groupWindow->isVisible());
			for (int i = 0; i < m_groupMembers.size(); i++)
			{
				m_groupMembers[i]->setVisibility(!m_isFriendListOpen && m_groupWindow->isVisible());
			}

			if (m_isFriendListOpen)
			{
				m_friendList->clearItems();

				const EFriendFlags friendFlags = EFriendFlags::k_EFriendFlagImmediate;
				const int friendCount = SteamFriends()->GetFriendCount(friendFlags);

				GridPosition gridPosition = GridPosition(float2(0, 0), float2(m_groupWindowSize.x - 50.0f, 50.0f), HorAlign::Left, VerAlign::Center);

				for (size_t iFriend = 0; iFriend < friendCount; iFriend++)
				{
					const CSteamID steamIdForFriend = SteamFriends()->GetFriendByIndex(iFriend, friendFlags);
					std::shared_ptr<FriendListItem> friendItem = std::make_shared<FriendListItem>(steamIdForFriend, gridPosition);

					m_friendList->addItem(friendItem);
				}
			}
			else
			{
				LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
				for (int i = 0; i < m_groupMembers.size(); i++)
				{
					if (i < groupInfo.members.size())
						m_groupMembers[i]->setText(groupInfo.members[i]);
					else
						m_groupMembers[i]->setText(L"");
				}
				m_currentTime = 0.0f;
			}
		}

		if (m_isFriendListOpen)
		{
			m_friendList->updateInteraction();

			for (int i = 0; i < m_friendList->getItemCount(); i++)
			{
				static_cast<FriendListItem*>(m_friendList->getItem(i).get())->update(dt);
			}
			std::string numberOfGroupMembersText = "Group: " + std::to_string(Network::getInstance()->getLobbyManager().getGroupInfo().members.size()) + "/8";
			m_numberOfGroupMembers->setText(str2wstr(numberOfGroupMembersText));
		}
		else
		{
			if (m_leaveGroupButton->isPressed())
			{
				Network::getInstance()->getLobbyManager().leaveGroupLobby();
				m_currentTime += m_updateGroupMembersInterval;
			}
			
			m_currentTime += dt;
			if (m_currentTime >= m_updateGroupMembersInterval)
			{
				m_currentTime = 0.0f;
				LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();

				if (groupInfo.members.size() == 1)
				{
					Network::getInstance()->getLobbyManager().leaveGroupLobby();
					groupInfo.members.clear();
				}

				for (int i = 0; i < m_groupMembers.size(); i++)
				{
					if (i < groupInfo.members.size())
						m_groupMembers[i]->setText(groupInfo.members[i]);
					else
						m_groupMembers[i]->setText(L"");
				}

				std::string numberOfGroupMembersText = "Group: " + std::to_string(Network::getInstance()->getLobbyManager().getGroupInfo().members.size()) + "/8";
				m_numberOfGroupMembers->setText(str2wstr(numberOfGroupMembersText));
			}
		}
	}
}