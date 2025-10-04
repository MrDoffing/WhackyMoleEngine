#include "pch.h"
#include "GroupMatchmakingWidget.h"
#include "Localization.h"

void GroupMatchmakingWidget::updateHover()
{
	if (m_selectedButton == 0)
	{
		m_backButton->setHover(true);
		m_createGroup->setHover(false);
	}
	else if (m_selectedButton == 1)
	{
		m_backButton->setHover(false);
		m_createGroup->setHover(true);
	}
}

void GroupMatchmakingWidget::updateWidgets(float dt)
{
	m_createGroup->updateInteraction(dt);
	if (m_createGroup->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_createGroup->setPressed(true);
	}
	else {
		m_createGroup->setPressed(false);
	}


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

void GroupMatchmakingWidget::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_root->setTranslation(screenSize);
	m_strip->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(screenSize.x, m_stripHeight * scale), HorAlign::Right, VerAlign::Bottom));

	m_playerBorder->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(m_stripHeight, m_stripHeight) * scale, HorAlign::Right, VerAlign::Bottom));
	m_playerIcon->setUIPosition(UIPosition(float2(-m_stripHeight * 0.5f, -m_stripHeight * 0.5f) * scale, m_profilePictureIconSize * scale, HorAlign::Center, VerAlign::Center));

	m_buttonTextFormat->setFontSize(m_backButtonFontSize * scale);

	m_createGroup->setEdgeRoundess(m_buttonOffset * 0.5f * scale);
	m_createGroup->setShadowOffset(m_buttonOffset * scale);
	m_createGroup->setUIPosition(UIPosition(float2(-m_stripHeight, -m_buttonOffset * 0.5f) * scale, float2(m_stripHeight, m_stripHeight) * scale, HorAlign::Right, VerAlign::Bottom));
	m_createGroup->init();

	m_backButton->setEdgeRoundess(m_backButtonRoundness * scale);
	m_backButton->setShadowOffset(m_backButtonShadow * scale);
	float2 backButtonSize = float2(m_backButton->getButtonTextMetrics().x + (m_backButtonTextPadding * 2.0f * scale), m_backButtonHeight * scale);
	m_backButton->setUIPosition(UIPosition(float2(-screenSize.x + (m_buttonPadding * scale), -(m_stripHeight + m_buttonPadding) * scale), backButtonSize, HorAlign::Left, VerAlign::Bottom));
	m_backButton->init();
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
			const CSteamID steamIdForFriend = SteamFriends()->GetFriendByIndex((int)iFriend, friendFlags);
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



GroupMatchmakingWidget::GroupMatchmakingWidget(UIPosition position)
{
	//Root
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	// Background strip
	m_strip = std::make_shared<UIRectangle>();
	m_strip->setSolidFillColor(UIPalette::Group::BackgroundStrip);
	m_root->addChild(m_strip);

	// Player border and icon
	m_playerBorder = std::make_shared<UIRectangle>();
	m_playerBorder->setSolidFillColor(UIPalette::Group::PlayerBorder);
	m_strip->addChild(m_playerBorder);

	m_playerIcon = std::make_shared<UIRectangle>();
	m_playerIcon->setSolidFillColor(UIPalette::Group::Background);
	m_playerBorder->addChild(m_playerIcon);

	m_buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_backButtonFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	// Create invite button - TODO: remove text and add icon
	m_createGroup = std::make_shared<UIButton>();
	m_createGroup->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Text);
	m_createGroup->setText(m_buttonTextFormat, L"+");
	m_playerBorder->addChild(m_createGroup);

	// Create back button
	m_backButton = std::make_shared<UIButton>();
	m_backButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_backButton->setText(m_buttonTextFormat, Localization::getInstance().getWString(L"ui.common.back"));
	m_playerBorder->addChild(m_backButton);

	//Set positions and sizes on the screen
	setUIPosition(position);

	m_button = std::make_shared<UIButton>(UIPosition(float2(0.0f, 0.0f), m_buttonSize));
	m_button->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.group.group")
	);
	m_button->setShadowOffset(5.0f);
	m_button->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_button->setEdgeRoundess(8.f);
	m_button->init();

	UIPosition groupWindowPosition = UIPosition(
		m_button->getUIPosition().getRightEdge() - m_groupWindowOffset.x - m_groupWindowSize.x,
		m_button->getUIPosition().getTopEdge() - m_groupWindowOffset.y - m_groupWindowSize.y,
		m_button->getUIPosition().getRightEdge(),
		m_button->getUIPosition().getTopEdge() - m_groupWindowOffset.y
	);

	m_window = std::make_shared<UIRectangle>(groupWindowPosition);
	m_window->setSolidFillColor(UIPalette::Purple);
	m_window->setSolidOutline(UIPalette::CarrotOrange, 8.0f);
	m_window->setRoundness(5.0f);

	UIPosition togglButtonPosition = UIPosition(
		float2(
			(groupWindowPosition.getLeftEdge() + groupWindowPosition.getRightEdge()) / 2.0f,
			groupWindowPosition.getTopEdge() + 45.0f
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

	UIPosition noFriendsOnlinePosition = UIPosition(
		groupWindowPosition.getLeftEdge() + 10.0f,
		togglButtonPosition.getBottomEdge() + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getRightEdge() - 10.0f,
		togglButtonPosition.getBottomEdge() + m_toggleButtonSize.y / 2.0f + 50.0f
	);
	m_noFriendsOnline = std::make_shared<Text>(
		noFriendsOnlinePosition,
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.group.no_friends_online")
	);

	UIPosition friendListPosition = UIPosition(
		groupWindowPosition.getLeftEdge() + 10.0f,
		togglButtonPosition.getBottomEdge() + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getRightEdge() - 10.0f,
		groupWindowPosition.getBottomEdge() - 10.0f
	);
	m_friendList = std::make_shared<ScrollableList>(friendListPosition);
	m_friendList->setItemPadding(15);
	m_friendList->setEdgePadding(0, 0, 15, 15);
	m_friendList->setListSelectable(false);

	UIPosition createGroupButtonPosition = UIPosition(
		groupWindowPosition.getLeftEdge() + 10.0f,
		togglButtonPosition.getBottomEdge() + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getRightEdge() - 10.0f,
		togglButtonPosition.getBottomEdge() + m_toggleButtonSize.y / 2.0f + 50.0f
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

	UIPosition leaveGroupButtonPosition = UIPosition(
		groupWindowPosition.getRightEdge() - m_leaveGroupButtonSize.x - 10.0f,
		togglButtonPosition.getBottomEdge() + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getRightEdge() - 10.0f,
		togglButtonPosition.getBottomEdge() + m_toggleButtonSize.y / 2.0f + m_leaveGroupButtonSize.y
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

	UIPosition numberOfGroupMembersPosition = UIPosition(
		groupWindowPosition.getLeftEdge() + 10.0f,
		togglButtonPosition.getBottomEdge() + 10.0f + m_toggleButtonSize.y / 2.0f,
		groupWindowPosition.getRightEdge() - 10.0f,
		togglButtonPosition.getBottomEdge() + m_toggleButtonSize.y / 2.0f + 50.0f
	);
	m_numberOfGroupMembers = std::make_shared<Text>(
		numberOfGroupMembersPosition,
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getWString(L"ui.group.group") + L": 0/8"
	);
	m_numberOfGroupMembers->setColor(UIPalette::V2::Orange);

	UIPosition groupStatePosition = UIPosition(
		groupWindowPosition.getLeftEdge() + 10.0f,
		numberOfGroupMembersPosition.getBottomEdge() + 5.0f + numberOfGroupMembersPosition.getHeight() / 2.0f,
		groupWindowPosition.getRightEdge() - 10.0f,
		numberOfGroupMembersPosition.getBottomEdge() + numberOfGroupMembersPosition.getHeight() / 2.0f + 15.0f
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
			UIPosition(
				groupWindowPosition.getLeftEdge() + 10.0f,
				groupStatePosition.getBottomEdge() + 10.0f,
				groupWindowPosition.getRightEdge() - 10.0f,
				groupStatePosition.getBottomEdge() + 90.0f * (i + 1)
			),
			UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			L""
		);
		groupMember->setLineBreakFormat(LineBreakFormat::Truncating);
		m_groupMembers.push_back(groupMember);
	}

	m_windowGroup = std::make_shared<UIGroup>();
	m_friendListGroup = std::make_shared<UIGroup>();
	m_groupListGroup = std::make_shared<UIGroup>();
	m_groupMembersGroup = std::make_shared<UIGroup>();

	m_root->addChild(m_windowGroup);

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

void GroupMatchmakingWidget::setBackButtonVisibility(bool visible)
{
	m_backButton->setVisibility(visible);
}

bool GroupMatchmakingWidget::backButtonPressed()
{
	bool pressed = false;
	if (m_backButton->isPressed() && m_backButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_backButton->setPressed(false);
	}
	return pressed;
}

void GroupMatchmakingWidget::update(float dt)
{
	//updateWidgets(dt);
	if (m_backButton->isVisible()) {
		m_backButton->updateInteraction(dt);
	}
	if (m_createGroup->isVisible()) {
		m_createGroup->updateInteraction(dt);
	}

	if (Controls::usingGamePad())
	{
		if (m_selectedButton == -1) {
			m_selectedButton = 0;
			updateHover();
		}
		if (GP::getInstance()->leftStickY() == 0.0f) {
			m_stickInUse = false;
		}
		if (Controls::controlPressed(Controls::DOWN) || (GP::getInstance()->leftStickX() < -0.5f && m_stickInUse == false)) {
			m_stickInUse = true;
			m_selectedButton = min(m_selectedButton + 1, 1);
			updateHover();
		}
		if (Controls::controlPressed(Controls::UP) || (GP::getInstance()->leftStickX() > 0.5f && m_stickInUse == false)) {
			m_stickInUse = true;
			m_selectedButton = max(m_selectedButton - 1, 0);
			updateHover();
		}
	}

	//check if pressed
	if (m_backButton->isVisible() && m_backButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_backButton->setPressed(true);
	}

	if (m_createGroup->isVisible() && m_createGroup->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_createGroup->setPressed(true);
	}

	//If pressed do action  (back is in a seprate function)
	if (m_createGroup->isPressed() && m_createGroup->checkPlayingAnimation() == false) {
		m_windowGroup->setVisibility(!m_windowGroup->isVisible());
		m_createGroup->setPressed(false);
		
	}

	// - - - - - - - - - - - - - - -

	if (m_createGroup->isPressed())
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
			UIPosition gridPosition = UIPosition(float2(0, 0), float2(m_groupWindowSize.x - 50.0f, 50.0f), HorAlign::Left, VerAlign::Center);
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

		m_currentTimeFriendList += (float)dt;
		if (m_currentTimeFriendList >= m_updateFriendListInterval)
		{
			m_currentTimeFriendList = 0.0f;

			UIPosition gridPosition = UIPosition(float2(0, 0), float2(m_groupWindowSize.x - 50.0f, 50.0f), HorAlign::Left, VerAlign::Center);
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
		
		m_currentTimeGroup += (float)dt;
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

			int numberOfMembers = (int)groupInfo.members.size();
			std::wstring numberOfGroupMembersText = Localization::getWString(L"ui.group.group") + L": " + std::to_wstring(numberOfMembers) + L"/8";
			m_numberOfGroupMembers->setText(numberOfGroupMembersText);
		}
	}
}

void GroupMatchmakingWidget::setInviteButtonVisibility(bool visible)
{
	m_createGroup->setVisibility(visible);
}

bool GroupMatchmakingWidget::checkMouseIntersection()
{
	return m_window->checkMouseIntersection() && m_windowGroup->isVisible();
}
