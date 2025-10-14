#include "pch.h"
#include "GroupMatchmakingWidget.h"
#include "Localization.h"

void GroupMatchmakingWidget::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	//Test
	m_testFriendListItem->refreshUI();

	m_root->setTranslation(screenSize);
	m_strip->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(screenSize.x, m_stripHeight * scale), HorAlign::Right, VerAlign::Bottom));

	m_playerBorder->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(m_stripHeight, m_stripHeight) * scale, HorAlign::Right, VerAlign::Bottom));
	m_playerIcon->setUIPosition(UIPosition(float2(-m_stripHeight * 0.5f, -m_stripHeight * 0.5f) * scale, m_profilePictureIconSize * scale, HorAlign::Center, VerAlign::Center));

	m_buttonTextFormat->setFontSize(m_utilityButtonFontSize * scale);

	m_createGroup->setEdgeRoundess(m_buttonOffset * 0.5f * scale);
	m_createGroup->setShadowOffset(m_buttonOffset * scale);
	m_createGroup->setUIPosition(UIPosition(float2(-m_stripHeight, -m_buttonOffset * 0.5f) * scale, float2(m_stripHeight, m_stripHeight) * scale, HorAlign::Right, VerAlign::Bottom));
	m_createGroup->init();

	m_backButton->setEdgeRoundess(m_utilityButtonRoundness * scale);
	m_backButton->setShadowOffset(m_utilityButtonShadow * scale);
	float2 backButtonSize = float2(m_backButton->getButtonTextMetrics().x + (m_utilityButtonTextPadding * 2.0f * scale), m_utilityButtonHeight * scale);
	m_backButton->setUIPosition(UIPosition(float2(-screenSize.x + (m_utilityPadding * scale), -m_utilityBarOffset * scale), backButtonSize, HorAlign::Left, VerAlign::Bottom));
	m_backButton->init();

	m_settingsButton->setEdgeRoundess(m_utilityButtonRoundness * scale);
	m_settingsButton->setShadowOffset(m_utilityButtonShadow * scale);
	float2 settingsButtonSize = float2(m_settingsButton->getButtonTextMetrics().x + (m_utilityButtonTextPadding * 2.0f * scale), m_utilityButtonHeight * scale);
	m_settingsButton->setUIPosition(UIPosition(float2(-screenSize.x + backButtonSize.x + ((m_utilityPadding + m_utilityBarOffset) * scale), -m_utilityBarOffset * scale), settingsButtonSize, HorAlign::Left, VerAlign::Bottom));
	m_settingsButton->init();

	m_windowGroup->setTranslation(float2(0.0f, -m_stripHeight) * scale);
	m_window->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_windowSize * scale, HorAlign::Right, VerAlign::Bottom));
	m_friendList->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(m_windowSize.x - m_windowOffset, m_windowSize.y) * scale, HorAlign::Right, VerAlign::Bottom));
	m_friendList->setTranslation(float2(-m_windowOffset, 0.0f));
	//m_friendList->setEdgePadding(m_listPadding * scale, m_listPadding * scale, m_listPadding * scale, m_listPadding * scale);

	m_frame->createShape({
	float2(screenSize.x - m_windowSize.x + m_frameHeight,  -m_windowSize.y -m_frameHeight) * scale,	//top left
	float2(screenSize.x - m_windowSize.x,  -m_windowSize.y) * scale,								//bottom left
	float2(screenSize.x, -m_windowSize.y) * scale,													//bottom right
	float2(screenSize.x, -m_windowSize.y - m_frameHeight) * scale,									//top right
	});

	m_frame->createShape({
	float2(-m_windowSize.x + m_frameHeight,  -m_windowSize.y - m_frameHeight) * scale,
	float2(-m_windowSize.x,  -m_windowSize.y) * scale,
	float2(0.0f, -m_windowSize.y) * scale,
	float2(0.0f, -m_windowSize.y - m_frameHeight) * scale
		});

	for (size_t i = 0; i < m_friends.size(); i++)
	{
		
	}

	for (size_t i = 0; i < m_groupMembers.size(); i++)
	{
		float2 position = float2(-(m_stripHeight * 0.5f) - (m_stripHeight * 2.0f) - 2.5f - (m_stripHeight * (float)i), -m_stripHeight * 0.5f);
		float2 posTest = float2(-100.0f * i, -m_stripHeight * 0.5f);
		m_groupMembers.at(i)->setUIPosition(UIPosition(position * scale, m_profilePictureIconSize * scale, HorAlign::Center, VerAlign::Center));
	}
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

	m_barGroup = std::make_shared<UIGroup>();
	m_windowGroup = std::make_shared<UIGroup>();
	m_friendListGroup = std::make_shared<UIGroup>();
	m_groupMembersGroup = std::make_shared<UIGroup>();
	m_root->addChild(m_barGroup);
	m_barGroup->addChild(m_groupMembersGroup);

	m_root->addChild(m_windowGroup);
	m_windowGroup->addChild(m_friendListGroup);

	// Background strip
	m_strip = std::make_shared<UIRectangle>();
	m_strip->setSolidFillColor(UIPalette::Group::Strip);
	m_barGroup->addChild(m_strip);

	// Player border and icon
	m_playerBorder = std::make_shared<UIRectangle>();
	m_playerBorder->setSolidFillColor(UIPalette::Group::PlayerBorder);
	m_strip->addChild(m_playerBorder);

	m_playerIcon = std::make_shared<UIRectangle>();
	m_playerIcon->setSolidFillColor(UIPalette::Group::Icon);
	m_playerBorder->addChild(m_playerIcon);

	m_buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_utilityButtonFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	// Create invite button - TODO: remove text and add icon
	m_createGroup = std::make_shared<UIButton>();
	m_createGroup->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Text);
	m_createGroup->setText(m_buttonTextFormat, L"+");
	m_playerBorder->addChild(m_createGroup);

	// Create back button
	m_backButton = std::make_shared<UIButton>();
	m_backButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_backButton->setText(m_buttonTextFormat, Localization::getInstance().getWString(L"ui.common.back"));
	//Localization::getWString(L"ui.common.exit")
	m_playerBorder->addChild(m_backButton);

	// Create settings button
	m_settingsButton = std::make_shared<UIButton>();
	m_settingsButton->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
	m_settingsButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.common.settings"));
	m_playerBorder->addChild(m_settingsButton);

	//Create window
	m_window = std::make_shared<UIRectangle>();
	m_window->setSolidFillColor(UIPalette::Group::Window);
	m_windowGroup->addChild(m_window);

	//Create frame for the window
	m_frame = std::make_shared<UIShape>();
	m_frame->setSolidFillColor(UIPalette::Group::Frame);
	m_windowGroup->addChild(m_frame);

	//Create scrollable list
	m_friendList = std::make_shared<ScrollableContentList>();
	m_window->addChild(m_friendList);

	//Create a test friend list item
	m_testFriendListItem = std::make_shared<FriendListItem>(std::make_shared<FriendInfo>(L"Testy"), UIPosition());
	m_root->addChild(m_testFriendListItem);


	//Create a temp group
	for (int i = 0; i < 8; i++)
	{
		std::shared_ptr<UIRectangle> groupMember = std::make_shared<UIRectangle>();
		groupMember->setSolidFillColor(UIPalette::Group::Icon);
		m_root->addChild(groupMember);
		m_groupMembers.push_back(groupMember);
	}

	for (size_t i = 0; i < 10; i++)
	{
		//std::shared_ptr<FriendListItem> friendItem = std::make_shared<FriendListItem>(std::make_shared<FriendInfo>(L"Steve"), UIPosition(float2(-200.0f, -100.0f), float2(200.0f, 100.0f), HorAlign::Right, VerAlign::Top));
		//m_friendListGroup->addChild(friendItem);
		//m_friendList->addItem(friendItem);
	}

	//getFriends();

	//Localization::getWString(L"ui.group.toggle")
	//Localization::getWString(L"ui.group.no_friends_online")
	//Localization::getWString(L"ui.group.create_group")
	//Localization::getWString(L"ui.group.leave")
	//Set positions and sizes on the screen

	this->setNeighbour(Neighbour::left, m_settingsButton);
	this->setNeighbour(Neighbour::down, m_createGroup);
	this->setNeighbour(Neighbour::right, m_createGroup);
	setUIPosition(position);
}

void GroupMatchmakingWidget::setBackButtonVisibility(bool visible)
{
	m_backButton->setVisibility(visible);
}

void GroupMatchmakingWidget::setSettingsButtonVisibility(bool visible)
{
	m_settingsButton->setVisibility(visible);
}

bool GroupMatchmakingWidget::backButtonPressed()
{
	bool pressed = false;
	if (m_backButton->isVisible()) {
		if (m_backButton->isPressed() && m_backButton->checkPlayingAnimation() == false) {
			pressed = true;
			m_backButton->setPressed(false);
		}
		else if (m_backButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
			m_backButton->setPressed(true);
		}
	}
	return pressed;
}

bool GroupMatchmakingWidget::settingsButtonPressed()
{
	bool pressed = false;
	if (m_settingsButton->isVisible()) {
		if (m_settingsButton->isPressed() && m_settingsButton->checkPlayingAnimation() == false) {
			pressed = true;
			m_settingsButton->setPressed(false);
		}
		else if (m_settingsButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
			m_settingsButton->setPressed(true);
		}
	}
	return pressed;
}

void GroupMatchmakingWidget::update(float dt)
{
	m_testFriendListItem->update(dt);

	if (m_backButton->isVisible()) {
		m_backButton->updateInteraction(dt);
	}
	if (m_settingsButton->isVisible()) {
		m_settingsButton->updateInteraction(dt);
	}
	if (m_createGroup->isVisible()) {
		m_createGroup->updateInteraction(dt);
	}

	//check if pressed
	if (m_backButton->isVisible() && m_backButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_backButton->setPressed(true);
	}

	if (m_createGroup->isVisible() && m_createGroup->isHovered() && Controls::controlReleased(Controls::CONFIRM) && m_createGroup->checkPlayingAnimation() == false) {
		m_windowGroup->setVisibility(!m_windowGroup->isVisible());
		m_createGroup->setPressed(m_windowGroup->isVisible());
	}

	//Change color of button based on state for clearity
	if (m_windowGroup->isVisible()) {
		m_friendList->updateInteraction(dt);
		//m_createGroup->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Base);
	}

	LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
	for (int i = 0; i < m_groupMembers.size(); i++)
	{
		//if player is group host, display kick button
		if (m_groupMembers.at(i)->checkMouseIntersection()) {
			m_groupMembers.at(i)->setSolidFillColor(UIPalette::Button::Back::Base);
			//if host then presses button, kick player from group
		}
		else {
			m_groupMembers.at(i)->setSolidFillColor(UIPalette::Group::Icon);
		}
		if (i < groupInfo.members.size())
		{
			// Convert UTF-8 -> UTF-16 (wstring)
			int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, groupInfo.members[i].c_str(), -1, nullptr, 0);
			std::wstring wstr(sizeNeeded - 1, 0);
			MultiByteToWideChar(CP_UTF8, 0, groupInfo.members[i].c_str(), -1, &wstr[0], sizeNeeded);
			//m_groupMembers[i]->setText(wstr);
		}
	}

	if (m_groupMembers.size() > groupInfo.members.size()) {
		//m_groupMembers.clear();
		//recreate group
	}
	m_currentTimeGroup = 0.0f;



	/*
	if (m_friendListGroup->isVisible()) {
		m_friendList->clearItems();
		for (int i = 0; i < m_friends.size(); i++)
		{
			if (m_friends[i]->isOnline())
			{
				std::shared_ptr<FriendListItem> friendItem = std::make_shared<FriendListItem>(m_friends[i], UIPosition(float2(0.0f, 0), float2(m_windowSize.x - 50.0f, 50.0f), HorAlign::Right, VerAlign::Top));
				m_friendList->addItem(friendItem);
			}
		}
		m_currentTimeFriendList = 0.0f;
	}
	*/

	if (m_friendListGroup->isVisible())
	{
		m_currentTimeFriendList += (float)dt;

	}
	// - - - - - - - - - - - - - - -

	/*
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
	*/
}

void GroupMatchmakingWidget::setInviteButtonVisibility(bool visible)
{
	m_createGroup->setVisibility(visible);
	if (!visible)
	{
		this->setNeighbour(Neighbour::right, nullptr);
		if (!m_settingsButton->isVisible()) {
			this->setNeighbour(Neighbour::left, m_backButton);
			this->setNeighbour(Neighbour::down, m_backButton);
		}
		else
		{
			this->setNeighbour(Neighbour::left, m_settingsButton);
			this->setNeighbour(Neighbour::down, m_settingsButton);
		}
	}
}

bool GroupMatchmakingWidget::checkMouseIntersection()
{
	return m_window->checkMouseIntersection() && m_windowGroup->isVisible();
}
