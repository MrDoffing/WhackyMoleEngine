#include "pch.h"
#include "GroupMatchmakingWidget.h"
#include "Localization.h"


class FriendInfo
{
private:
	CSteamID m_steamId;

public:

	FriendInfo(CSteamID steamId)
	{
		m_steamId = steamId;
	}

	bool isOnline()
	{
		FriendGameInfo_t gameInfo;
		SteamFriends()->GetFriendGamePlayed(m_steamId, &gameInfo);
		bool isPlayingSameGame = (gameInfo.m_gameID == CGameID(SteamUtils()->GetAppID()));
		return isPlayingSameGame;
	}

	std::wstring getName()
	{
		const char* utf8Name = SteamFriends()->GetFriendPersonaName(m_steamId);
		
		// Convert UTF-8 -> UTF-16 (wstring)
		int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, utf8Name, -1, nullptr, 0);
		std::wstring wstr(sizeNeeded - 1, 0);
		MultiByteToWideChar(CP_UTF8, 0, utf8Name, -1, &wstr[0], sizeNeeded);
		
		return wstr;
	}

	CSteamID getSteamId() const
	{
		return m_steamId;
	}
};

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
	FriendListItem(std::shared_ptr<FriendInfo> friendInfo, GridPosition gridPosition)
	{
		m_steamId = friendInfo->getSteamId();
		setGridPosition(gridPosition);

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

		m_friendName = std::make_shared<Text>(
			GridPosition(
				float2(),
				float2(gridPosition.getAbsolutePosition().m_width - m_buttonSize.x, gridPosition.getAbsolutePosition().m_height),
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




void GroupMatchmakingWidget::updateWidgets(double dt)
{
	m_button->updateInteraction(dt);

	if (m_windowGroup->isVisible())
	{
		m_toggleButton->updateInteraction(dt);

		if (m_groupListGroup->isVisible())
		{
			m_createGroupButton->updateInteraction(dt);

			if (m_groupMembersGroup->isVisible())
				m_leaveGroupButton->updateInteraction(dt);
		}
		else if (m_friendListGroup->isVisible())
		{
			m_friendList->updateInteraction();
		}
	}

	if (m_button->checkMouseIntersection() && IO::mousePressed(IO::LEFT))
		m_button->setPressed(true);
	else
		m_button->setPressed(false);

	if (m_toggleButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT))
		m_toggleButton->setPressed(true);
	else
		m_toggleButton->setPressed(false);

	if (m_createGroupButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT))
		m_createGroupButton->setPressed(true);
	else
		m_createGroupButton->setPressed(false);

	if (m_leaveGroupButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT))
		m_leaveGroupButton->setPressed(true);
	else
		m_leaveGroupButton->setPressed(false);

}

void GroupMatchmakingWidget::getFriends()
{
	m_friends.clear();

	if (Network::getInstance()->m_steamConnected)
	{
		const EFriendFlags friendFlags = EFriendFlags::k_EFriendFlagImmediate;
		const int friendCount = SteamFriends()->GetFriendCount(friendFlags);

		for (size_t iFriend = 0; iFriend < friendCount; iFriend++)
		{
			const CSteamID steamIdForFriend = SteamFriends()->GetFriendByIndex(iFriend, friendFlags);
			std::shared_ptr<FriendInfo> friendInfo = std::make_shared<FriendInfo>(steamIdForFriend);
			m_friends.push_back(friendInfo);
		}
	}
}

std::wstring GroupMatchmakingWidget::convertGroupStateToString(GroupState state)
{
	std::wstring stateText = L"";

	switch (state)
	{
	case GroupState::Idle:
		stateText = Localization::getWString(L"ui.group.idle");
		break;
	case GroupState::Matchmaking:
		stateText = Localization::getWString(L"ui.group.matchmaking");
		break;
	case GroupState::InMatchLobby:
		stateText = Localization::getWString(L"ui.group.in_match_lobby");
		break;
	}

	return stateText;
}



GroupMatchmakingWidget::GroupMatchmakingWidget(GridPosition gridPosition)
{
	this->setGridPosition(gridPosition);

	m_button = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), m_buttonSize));
	m_button->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.group.group")
	);
	m_button->setShadowOffset(5.0f);
	m_button->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_button->setEdgeRoundess(8.f);
	m_button->init();

	GridPosition groupWindowPosition = GridPosition(
		m_button->getAbsolutePositon().m_right - m_groupWindowOffset.x - m_groupWindowSize.x,
		m_button->getAbsolutePositon().m_top - m_groupWindowOffset.y - m_groupWindowSize.y,
		m_button->getAbsolutePositon().m_right,
		m_button->getAbsolutePositon().m_top - m_groupWindowOffset.y
	);

	m_window = std::make_shared<UIRectangle>(groupWindowPosition);
	m_window->setSolidFillColor(UIPalette::Purple);
	m_window->setSolidOutline(UIPalette::CarrotOrange, 8.0f);
	m_window->setRoundness(5.0f);

	GridPosition togglButtonPosition = GridPosition(
		float2(
			(groupWindowPosition.getAbsolutePosition().m_left + groupWindowPosition.getAbsolutePosition().m_right) / 2.0f,
			groupWindowPosition.getAbsolutePosition().m_top + 45.0f
		),
		m_toggleButtonSize,
		HorAlign::Center, VerAlign::Center
	);
	m_toggleButton = std::make_shared<UIButton>(togglButtonPosition);
	m_toggleButton->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.group.toggle")
	);
	m_toggleButton->setShadowOffset(5.0f);
	m_toggleButton->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_toggleButton->setEdgeRoundess(8.f);
	m_toggleButton->init();

	GridPosition noFriendsOnlinePosition = GridPosition(
		groupWindowPosition.getAbsolutePosition().m_left + 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + m_toggleButtonSize.y / 2.0f + 50.0f
	);
	m_noFriendsOnline = std::make_shared<Text>(
		noFriendsOnlinePosition,
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.group.no_friends_online")
	);

	GridPosition friendListPosition = GridPosition(
		groupWindowPosition.getAbsolutePosition().m_left + 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
		groupWindowPosition.getAbsolutePosition().m_bottom - 10.0f
	);
	m_friendList = std::make_shared<ScrollableList>(friendListPosition);
	m_friendList->setItemPadding(15);
	m_friendList->setEdgePadding(0, 0, 15, 15);
	m_friendList->setListSelectable(false);

	GridPosition createGroupButtonPosition = GridPosition(
		groupWindowPosition.getAbsolutePosition().m_left + 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + m_toggleButtonSize.y / 2.0f + 50.0f
	);
	m_createGroupButton = std::make_shared<UIButton>(createGroupButtonPosition);
	m_createGroupButton->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.group.create_group")
	);
	m_createGroupButton->setShadowOffset(5.0f);
	m_createGroupButton->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_createGroupButton->setEdgeRoundess(8.f);
	m_createGroupButton->init();

	GridPosition leaveGroupButtonPosition = GridPosition(
		groupWindowPosition.getAbsolutePosition().m_right - m_leaveGroupButtonSize.x - 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + m_toggleButtonSize.y / 2.0f + m_leaveGroupButtonSize.y
	);
	m_leaveGroupButton = std::make_shared<UIButton>(leaveGroupButtonPosition);
	m_leaveGroupButton->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.group.leave")
	);
	m_leaveGroupButton->setShadowOffset(5.0f);
	m_leaveGroupButton->setColor(UIPalette::V2::Red, UIPalette::V2::DarkRed, UIPalette::White);
	m_leaveGroupButton->setEdgeRoundess(8.f);
	m_leaveGroupButton->init();

	GridPosition numberOfGroupMembersPosition = GridPosition(
		groupWindowPosition.getAbsolutePosition().m_left + 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
		togglButtonPosition.getAbsolutePosition().m_bottom + m_toggleButtonSize.y / 2.0f + 50.0f
	);
	m_numberOfGroupMembers = std::make_shared<Text>(
		numberOfGroupMembersPosition,
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.group.group") + L": 0/8"
	);
	m_numberOfGroupMembers->setColor(UIPalette::V2::Orange);

	GridPosition groupStatePosition = GridPosition(
		groupWindowPosition.getAbsolutePosition().m_left + 10.0f,
		numberOfGroupMembersPosition.getAbsolutePosition().m_bottom + 5.0f + numberOfGroupMembersPosition.getAbsolutePosition().m_height / 2.0f,
		groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
		numberOfGroupMembersPosition.getAbsolutePosition().m_bottom + numberOfGroupMembersPosition.getAbsolutePosition().m_height / 2.0f + 15.0f
	);
	m_groupState = std::make_shared<Text>(
		groupStatePosition,
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 35.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L""
	);
	m_groupState->setColor(UIPalette::V2::Orange);

	for (int i = 0; i < 8; i++)
	{
		std::shared_ptr<Text> groupMember = std::make_shared<Text>(
			GridPosition(
				groupWindowPosition.getAbsolutePosition().m_left + 10.0f,
				groupStatePosition.getAbsolutePosition().m_bottom + 10.0f,
				groupWindowPosition.getAbsolutePosition().m_right - 10.0f,
				groupStatePosition.getAbsolutePosition().m_bottom + 90.0f * (i + 1)
			),
			UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			L""
		);
		groupMember->setLineBreakFormat(LineBreakFormat::Truncating);
		m_groupMembers.push_back(groupMember);
	}

	m_UIRoot = std::make_shared<UIGroup>();
	m_windowGroup = std::make_shared<UIGroup>();
	m_friendListGroup = std::make_shared<UIGroup>();
	m_groupListGroup = std::make_shared<UIGroup>();
	m_groupMembersGroup = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);

	m_UIRoot->addChild(m_button);
	m_UIRoot->addChild(m_windowGroup);

	m_windowGroup->addChild(m_window);
	m_windowGroup->addChild(m_friendListGroup);
	m_windowGroup->addChild(m_groupListGroup);
	m_windowGroup->addChild(m_toggleButton);
	m_windowGroup->setVisibility(false);

	m_friendListGroup->addChild(m_friendList);
	m_friendListGroup->addChild(m_noFriendsOnline);
	m_friendListGroup->setVisibility(false);

	m_groupListGroup->addChild(m_createGroupButton);
	m_groupListGroup->addChild(m_groupMembersGroup);

	m_groupMembersGroup->addChild(m_leaveGroupButton);
	m_groupMembersGroup->addChild(m_groupState);
	m_groupMembersGroup->addChild(m_numberOfGroupMembers);
	for (int i = 0; i < m_groupMembers.size(); i++)
	{
		m_groupMembersGroup->addChild(m_groupMembers[i]);
	}
	m_groupMembersGroup->setVisibility(false);
	
	getFriends();
}



void GroupMatchmakingWidget::update(double dt)
{
	updateWidgets(dt);

	if (m_button->isPressed())
	{
		m_windowGroup->setVisibility(!m_windowGroup->isVisible());
	}

	if (m_toggleButton->isPressed())
	{
		m_groupListGroup->setVisibility(m_friendListGroup->isVisible());
		m_friendListGroup->setVisibility(!m_friendListGroup->isVisible());

		if (m_friendListGroup->isVisible())
		{
			m_friendList->clearItems();
			GridPosition gridPosition = GridPosition(float2(0, 0), float2(m_groupWindowSize.x - 50.0f, 50.0f), HorAlign::Left, VerAlign::Center);
			for (int i = 0; i < m_friends.size(); i++)
			{
				if (m_friends[i]->isOnline())
				{
					std::shared_ptr<FriendListItem> friendItem = std::make_shared<FriendListItem>(m_friends[i], gridPosition);
					m_friendList->addItem(friendItem);
				}
			}
			m_currentTimeFriendList = 0.0f;
			
			if (m_friendList->getItemCount() == 0)
				m_noFriendsOnline->setVisibility(true);
			else
				m_noFriendsOnline->setVisibility(false);

		}
		else
		{
			LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();

			for (int i = 0; i < m_groupMembers.size(); i++)
			{
				if (i < groupInfo.members.size())
				{
					// Convert UTF-8 -> UTF-16 (wstring)
					int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, groupInfo.members[i].c_str(), -1, nullptr, 0);
					std::wstring wstr(sizeNeeded - 1, 0);
					MultiByteToWideChar(CP_UTF8, 0, groupInfo.members[i].c_str(), -1, &wstr[0], sizeNeeded);

					m_groupMembers[i]->setText(wstr);
				}
				else
					m_groupMembers[i]->setText(L"");
			}
			m_currentTimeGroup = 0.0f;
		}
	}

	if (m_friendListGroup->isVisible())
	{

		m_currentTimeFriendList += dt;
		if (m_currentTimeFriendList >= m_updateFriendListInterval)
		{
			m_currentTimeFriendList = 0.0f;

			GridPosition gridPosition = GridPosition(float2(0, 0), float2(m_groupWindowSize.x - 50.0f, 50.0f), HorAlign::Left, VerAlign::Center);
			for (int i = 0; i < m_friends.size(); i++)
			{
				bool isOnline = m_friends[i]->isOnline();
				bool matchFound = false;
				for (int j = 0; j < m_friendList->getItemCount(); j++)
				{
					if (static_cast<FriendListItem*>(m_friendList->getItem(j).get())->getSteamId() == m_friends[i]->getSteamId())
					{
						matchFound = true;
						if (!isOnline)
							m_friendList->removeItem(m_friendList->getItem(j));
						break;
					}
				}

				if(!matchFound && isOnline)
				{
					std::shared_ptr<FriendListItem> friendItem = std::make_shared<FriendListItem>(m_friends[i], gridPosition);
					m_friendList->addItem(friendItem);
				}
			}

			if (m_friendList->getItemCount() == 0)
				m_noFriendsOnline->setVisibility(true);
			else
				m_noFriendsOnline->setVisibility(false);

		}

		for (int i = 0; i < m_friendList->getItemCount(); i++)
			static_cast<FriendListItem*>(m_friendList->getItem(i).get())->update(dt);

	}
	else
	{

		if (m_createGroupButton->isPressed())
		{
			if (Network::getInstance()->m_steamConnected)
			{
				Network::getInstance()->getLobbyManager().createGroupLobby();
				m_currentTimeGroup += m_updateGroupMembersInterval;
			}
			else
			{
				NotificationEvent disconnectedNotification;
				disconnectedNotification.title = Localization::getWString(L"ui.start.steam_not_connected_title");
				disconnectedNotification.message = Localization::getWString(L"ui.start.multiplayer_ununavailable");
				disconnectedNotification.type = NotificationEvent::NotificationType::Error;
				disconnectedNotification.dispatch();
			}
		}

		if (m_leaveGroupButton->isPressed())
		{
			Network::getInstance()->getLobbyManager().leaveGroupLobby();
			m_currentTimeGroup += m_updateGroupMembersInterval;
		}
		
		m_currentTimeGroup += dt;
		if (m_currentTimeGroup >= m_updateGroupMembersInterval)
		{
			m_currentTimeGroup = 0.0f;
			LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
			std::wstring groupStateText = convertGroupStateToString(groupInfo.m_groupState);

			m_groupMembersGroup->setVisibility(groupInfo.isInGroup);
			m_createGroupButton->setVisibility(!groupInfo.isInGroup);

			m_groupState->setText(groupStateText);

			for (int i = 0; i < m_groupMembers.size(); i++)
			{
				if (i < groupInfo.members.size())
					m_groupMembers[i]->setText(groupInfo.members[i]);
				else
					m_groupMembers[i]->setText(L"");
			}

			int numberOfMembers = groupInfo.members.size();
			std::wstring numberOfGroupMembersText = Localization::getWString(L"ui.group.group") + L": " + std::to_wstring(numberOfMembers) + L"/8";
			m_numberOfGroupMembers->setText(numberOfGroupMembersText);
		}
	}
}

bool GroupMatchmakingWidget::checkMouseIntersection()
{
	return m_window->checkMouseIntersection() && m_windowGroup->isVisible();
}
