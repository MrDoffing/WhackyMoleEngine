#include "pch.h"
#include "GroupMatchmakingWidget.h"
#include "Network.h"
#include "Localization.h"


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
	bool m_invite = false;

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
			if (!groupInfo.isInGroup)
				Network::getInstance()->getLobbyManager().createGroupLobby();
			m_invite = true;
		}
		
		if (m_invite)
		{
			LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
			if (groupInfo.isInGroup)
			{
				Network::getInstance()->getLobbyManager().inviteToGroupLobby(m_friendSteamId);
				m_invite = false;
			}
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

	bool isOnline()
	{
		return m_isPlayingSameGame;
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
		Localization::getWString(L"ui.group.group")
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
	m_leaveGroupButton->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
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
	m_friendListGroup->setVisibility(false);

	m_groupListGroup->addChild(m_createGroupButton);
	m_groupListGroup->addChild(m_groupMembersGroup);

	m_groupMembersGroup->addChild(m_leaveGroupButton);
	m_groupMembersGroup->addChild(m_numberOfGroupMembers);
	for (int i = 0; i < m_groupMembers.size(); i++)
	{
		m_groupMembersGroup->addChild(m_groupMembers[i]);
	}
	m_groupMembersGroup->setVisibility(false);
	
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
		LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();

		m_groupListGroup->setVisibility(m_friendListGroup->isVisible());
		m_friendListGroup->setVisibility(!m_friendListGroup->isVisible());

		if (m_friendListGroup->isVisible())
		{
			m_friendList->clearItems();
			m_friendListItems.clear();

			if (Network::getInstance()->m_steamConnected)
			{
				const EFriendFlags friendFlags = EFriendFlags::k_EFriendFlagImmediate;
				const int friendCount = SteamFriends()->GetFriendCount(friendFlags);
				GridPosition gridPosition = GridPosition(float2(0, 0), float2(m_groupWindowSize.x - 50.0f, 50.0f), HorAlign::Left, VerAlign::Center);

				for (size_t iFriend = 0; iFriend < friendCount; iFriend++)
				{
					const CSteamID steamIdForFriend = SteamFriends()->GetFriendByIndex(iFriend, friendFlags);
					FriendGameInfo_t gameInfo;
					SteamFriends()->GetFriendGamePlayed(steamIdForFriend, &gameInfo);
					std::shared_ptr<FriendListItem> friendItem = std::make_shared<FriendListItem>(steamIdForFriend, gridPosition);
					bool isPlayingSameGame = (gameInfo.m_gameID == CGameID(SteamUtils()->GetAppID()));

					m_friendListItems.push_back(friendItem);
					if (isPlayingSameGame)
					{
						m_friendList->addItem(friendItem);
					}
				}
			}
		}
		else
		{
			for (int i = 0; i < m_groupMembers.size(); i++)
			{
				if (i < groupInfo.members.size())
					m_groupMembers[i]->setText(groupInfo.members[i]);
				else
					m_groupMembers[i]->setText(L"");
			}
			m_currentTimeGroup = 0.0f;
		}
	}

	if (m_friendListGroup->isVisible())
	{
		m_friendList->clearItems();

		if (Network::getInstance()->m_steamConnected)
		{
			for (int i = 0; i < m_friendListItems.size(); i++)
			{
				static_cast<FriendListItem*>(m_friendListItems[i].get())->update(dt);
				if (static_cast<FriendListItem*>(m_friendListItems[i].get())->isOnline())
				{
					m_friendList->addItem(m_friendListItems[i]);
				}
			}
		}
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

			m_groupMembersGroup->setVisibility(groupInfo.isInGroup);
			m_createGroupButton->setVisibility(!groupInfo.isInGroup);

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
