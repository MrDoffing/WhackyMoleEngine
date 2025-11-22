#include "pch.h"
#include "GroupMatchmakingWidget.h"
#include "Localization.h"
#include "UIEvents.h"
#include <algorithm>

void GroupMatchmakingWidget::refreshUI()
{
	//if (m_createGroup->isVisible())
	//{
	//	m_createGroup->setPressed(false);
	//	m_windowGroup->setVisibility(false);
	//}

	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_root->setTranslation(screenSize);
	m_strip->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(screenSize.x, m_stripHeight * scale), HorAlign::Right, VerAlign::Bottom));

	m_playerBorder->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(m_stripHeight, m_stripHeight) * scale, HorAlign::Right, VerAlign::Bottom));
	m_playerIcon->setUIPosition(UIPosition(float2(-m_stripHeight * 0.5f, -m_stripHeight * 0.5f) * scale, m_profilePictureIconSize * scale, HorAlign::Center, VerAlign::Center));

	m_playerAvatar->setUIPosition(UIPosition(float2(-m_stripHeight * 0.5f, -m_stripHeight * 0.5f) * scale, m_profilePictureIconSize * scale, HorAlign::Center, VerAlign::Center));

	m_buttonTextFormat->setFontSize(m_utilityButtonFontSize * scale);

	m_leaveGroup->setEdgeRoundess(m_buttonRoundness * scale);
	m_leaveGroup->setShadowOffset(m_buttonShadow * scale);
	m_leaveGroup->setUIPosition(UIPosition(float2(-m_stripHeight * 0.5f, (-m_stripHeight - m_buttonIndent) * 0.5f) * scale, float2(m_buttonSize, m_buttonSize) * scale, HorAlign::Center, VerAlign::Center));
	m_leaveGroup->init();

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

	m_friendList->setUIPosition(UIPosition(float2(0.0f, 0.0f), float2(m_windowSize.x - m_windowOffset, m_windowSize.y) * scale, HorAlign::Right, VerAlign::Bottom));
	m_friendList->setTranslation(float2(-m_windowOffset, 0.0f) * scale);
	getFriends();

	getGroupMembers();
}

void GroupMatchmakingWidget::getGroupMembers()
{
	float scale = getGlobalScale();

	//Clear old members
	for (size_t i = 0; i < m_groupMembers.size(); i++)
	{
		m_barGroup->removeChild(m_groupMembers.at(i).group);
	}
	m_groupMembers.clear();

	if (Network::getInstance()->m_steamConnected)
	{
		LobbyGroupInfo groupInfo = Network::getInstance()->getLobbyManager().getGroupInfo();
		//groupInfo.members.size()
		for (int iMember = 0; iMember < groupInfo.members.size(); iMember++)
		{
			GroupMember newMember;

			std::shared_ptr<FriendInfo> friendInfo = std::make_shared<FriendInfo>(groupInfo.steamId.at(iMember));
			//std::shared_ptr<FriendInfo> friendInfo = std::make_shared<FriendInfo>(L"Steve");
			newMember.friendInfo = friendInfo;

			float2 position = float2(-(m_stripHeight * 0.5f) - (m_stripHeight * 2.0f) - 2.5f - (m_stripHeight * (float)iMember), -m_stripHeight * 0.5f);
			if (m_createGroup->isVisible())
			{
				position = float2(-(m_stripHeight * 0.5f) - (m_stripHeight * 2.0f) - 2.5f - (m_stripHeight * (float)iMember), -m_stripHeight * 0.5f);
			}
			else {
				position = float2(-(m_stripHeight * 0.5f) - (m_stripHeight)-2.5f - (m_stripHeight * (float)iMember), -m_stripHeight * 0.5f);
			}
			std::shared_ptr<SVGLoader> tempIcon = std::make_shared<SVGLoader>(UIPosition(position * scale, m_profilePictureIconSize * scale, HorAlign::Center, VerAlign::Center), L"Group_TempGroupIcon.svg");
			std::shared_ptr<Text> tempName = std::make_shared<Text>(
				UIPosition(),
				UITextFormats::CreateFormat(
					UIFonts::GameUI::General(),
					m_nameFontSize * scale,
					DWRITE_TEXT_ALIGNMENT_CENTER,
					DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				friendInfo->getName()
			);

			// avatar
			std::shared_ptr<Image> tempAvatar = std::make_shared<Image>(UIPosition(position * scale, m_profilePictureIconSize * scale, HorAlign::Center, VerAlign::Center));
			const bool loadedAvatar = friendInfo->loadFriendAvatar(tempAvatar);

			// avatar hitbox (used as hitbox only)
			std::shared_ptr<UIRectangle> tempAvatarHitbox = std::make_shared<UIRectangle>(UIPosition(position * scale, m_profilePictureIconSize * scale, HorAlign::Center, VerAlign::Center));
			tempAvatarHitbox->setSolidFillColor(UIPalette::Transparent);

			//tempName->setUIPosition(UIPosition(float2(position.x + (m_stripHeight * 0.5f), position.y - (m_stripHeight * 0.5f) - m_utilityPadding) * scale, tempName->getTextMetrics(), HorAlign::Right, VerAlign::Bottom));
			tempName->setUIPosition(UIPosition(float2(position.x + (m_stripHeight * 0.5f) - m_namePadding, position.y - (m_stripHeight * 0.5f) - (m_namePadding * 2.0f)) * scale, tempName->getTextMetrics(), HorAlign::Right, VerAlign::Bottom));
			std::shared_ptr<UIRectangle> tempBackground = std::make_shared<UIRectangle>(UIPosition(
				float2(position.x + (m_stripHeight * 0.5f), position.y - (m_stripHeight * 0.5f) - m_namePadding) * scale, 
				tempName->getTextMetrics() + float2(m_namePadding * 2.0f, m_namePadding * 2.0f),
				HorAlign::Right, 
				VerAlign::Bottom));
			tempBackground->setSolidFillColor(UIPalette::Group::Icon);

			std::shared_ptr<UIButton> tempButton = std::make_shared<UIButton>();
			tempButton->setUIPosition(UIPosition(position * scale, float2(m_buttonSize, m_buttonSize) * scale, HorAlign::Center, VerAlign::Center));
			tempButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
			tempButton->setEdgeRoundess(m_buttonRoundness * scale);
			tempButton->setShadowOffset(m_buttonOffset * scale);
			tempButton->setText(m_buttonTextFormat, L"-");
			tempButton->init();
			tempButton->setVisibility(false);

			newMember.group = std::make_shared<UIGroup>();
			newMember.background = tempBackground;
			newMember.picture = tempIcon;
			newMember.avatar = tempAvatar;
			newMember.avatarHitbox = tempAvatarHitbox;
			newMember.name = tempName;
			newMember.kickButton = tempButton;

			newMember.avatar->setVisibility(loadedAvatar);
			newMember.picture->setVisibility(!loadedAvatar); // use picture is avatar not available

			newMember.group->addChild(newMember.picture);
			newMember.group->addChild(newMember.avatar);
			newMember.group->addChild(newMember.avatarHitbox);
			newMember.group->addChild(newMember.background);
			newMember.group->addChild(newMember.name);
			newMember.group->addChild(newMember.kickButton);
			m_barGroup->addChild(newMember.group);
			m_groupMembers.push_back(newMember);
		}
	}
}

void GroupMatchmakingWidget::getFriends()
{
	float scale = getGlobalScale();
	m_friendList->clearItems();
	m_friends.clear();
	m_friendListGroup->setVisibility(false);
	std::vector<std::shared_ptr<FriendListItem>> friendItems;
	if (Network::getInstance()->m_steamConnected)
	{
		const EFriendFlags friendFlags = EFriendFlags::k_EFriendFlagImmediate;
		const int friendCount = SteamFriends()->GetFriendCount(friendFlags);

		friendItems.reserve(friendCount);
		for (size_t iFriend = 0; iFriend < friendCount; iFriend++)
		{
			const CSteamID steamIdForFriend = SteamFriends()->GetFriendByIndex((int)iFriend, friendFlags);
			std::shared_ptr<FriendInfo> friendInfo = std::make_shared<FriendInfo>(steamIdForFriend);
			std::shared_ptr<FriendListItem> friendItem = std::make_shared<FriendListItem>(friendInfo, UIPosition(float2(0.0f, 0.0f), m_blockSize * scale, HorAlign::Right, VerAlign::Bottom));
			friendItem->setIsRootParent();
			friendItems.push_back(friendItem);
		}

		std::stable_partition(friendItems.begin(), friendItems.end(),
			[](const std::shared_ptr<FriendListItem>& friendItem)
			{
				return friendItem->getStatus() != FriendListItem::Status::Offline;
			});
	}

	m_friends.clear();
	for (size_t index = 0; index < friendItems.size(); index++)
	{
		const auto& friendItem = friendItems.at(index);
		friendItem->setTranslation(float2(-5.0f, -525.0f + ((m_blockSize.y + m_blockPadding) * index)) * scale);
		m_friendListGroup->addChild(friendItem);
		m_friendList->addItem(friendItem);
		m_friends.push_back(friendItem);
	}

	m_friendListGroup->setVisibility(true);
	m_friendList->setContentHeight((((m_blockSize.y + m_blockPadding) * m_friends.size()) + m_blockPadding) * scale);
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
	m_windowGroup->setVisibility(false);
	m_friendListGroup = std::make_shared<UIGroup>();
	m_root->addChild(m_barGroup);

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

	m_playerAvatar = std::make_shared<Image>();
	const bool loadedAvatar = FriendInfo::loadFriendAvatar(Network::getInstance()->getSteamId(), m_playerAvatar);
	m_playerAvatar->setVisibility(loadedAvatar);
	m_playerBorder->addChild(m_playerAvatar);

	m_playerIcon = std::make_shared<SVGLoader>(UIPosition(), L"Group_TempGroupIcon.svg");
	m_playerIcon->setVisibility(!loadedAvatar);
	m_playerBorder->addChild(m_playerIcon);


	m_buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_utilityButtonFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	// Create invite button - TODO: remove text and add icon
	m_createGroup = std::make_shared<UIButton>();
	m_createGroup->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Text);
	m_createGroup->setText(m_buttonTextFormat, L"+");
	m_playerBorder->addChild(m_createGroup);

	m_leaveGroup = std::make_shared<UIButton>();
	m_leaveGroup->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_leaveGroup->setText(m_buttonTextFormat, L"-");
	m_leaveGroup->setVisibility(false);
	m_playerBorder->addChild(m_leaveGroup);

	// Create back button
	m_backButton = std::make_shared<UIButton>();
	m_backButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	//Localization::getWString(L"ui.common.exit")
	m_playerBorder->addChild(m_backButton);

	// Create settings button
	m_settingsButton = std::make_shared<UIButton>();
	m_settingsButton->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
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

	getFriends();
	getGroupMembers();

	//Localization::getWString(L"ui.group.toggle")
	//Localization::getWString(L"ui.group.no_friends_online")
	//Localization::getWString(L"ui.group.create_group")
	//Localization::getWString(L"ui.group.leave")
	//Set positions and sizes on the screen

	/*
	UIRect contentListRect = D2D1::RectF(contentRect.left, contentRect.top, contentRect.right - 37, contentRect.bottom);
	std::shared_ptr<ScrollableContentList> contentList = std::make_shared<ScrollableContentList>(UIPosition(contentListRect));
	contentGroup->addChild(contentList);
	const float itemHeight = 75.f;
	const float itemVerOffset = 10.f;
	const int numberOfItems = 12;
	contentList->setContentHeight(itemHeight * numberOfItems + itemVerOffset * (numberOfItems - 1));
	*/

	m_friendList->setNeighbour(Neighbour::left, m_createGroup);
	m_friendList->setNeighbour(Neighbour::right, m_createGroup);
	m_createGroup->setNeighbour(Neighbour::up, m_friendList);
	m_settingsButton->setNeighbour(Neighbour::right, m_createGroup);
	m_settingsButton->setNeighbour(Neighbour::left, m_backButton);
	m_backButton->setNeighbour(Neighbour::right, m_settingsButton);

	m_backButtonLocalizationKey = L"ui.common.back";
	m_settingsButtonLocalizationKey = L"ui.common.settings";

	refreshLocalization();

	EventListener::attach<LocalizationChangedEvent>();

	setUIPosition(position);
}

const std::shared_ptr<UINode>& GroupMatchmakingWidget::getNeighbour(Neighbour neighbour) const
{
	if (neighbour == Neighbour::left)
		if (m_settingsButton->isVisible())
		{
			return m_settingsButton;
		}
		else
		{
			return m_backButton;
		}
	else if (neighbour == Neighbour::right)
		if (m_createGroup->isVisible())
		{
			return m_createGroup;
		}
		else
		{
			return nullptr;
		}
	else if (neighbour == Neighbour::up)
		return nullptr;
	else if (neighbour == Neighbour::down)
		if (m_createGroup->isVisible())
		{
			return m_createGroup;
		}
		else
		{
			return m_backButton;
		}
	else
		return nullptr;
}

bool GroupMatchmakingWidget::setNeighbour(Neighbour neighbour, const std::shared_ptr<UINode>& node)
{
	if (node.get() == nullptr)
		return false; // empty object

	if (neighbour == Neighbour::left) {
		return false;
	}
	else if (neighbour == Neighbour::right) {
		return false;
	}
	else if (neighbour == Neighbour::up) {
		m_settingsButton->setNeighbour(Neighbour::up, node);
		m_backButton->setNeighbour(Neighbour::up, node);
		return true;
	}
	else if (neighbour == Neighbour::down) {
		return false;
	}
	return false;
}

void GroupMatchmakingWidget::setBackButtonText(std::wstring text)
{
	m_backButtonLocalizationKey.clear();
	m_backButton->setText(m_buttonTextFormat, text);
	refreshUI();
}

void GroupMatchmakingWidget::setBackButtonLocalizationKey(const std::wstring& key)
{
	m_backButtonLocalizationKey = key;
	refreshLocalization();
}

void GroupMatchmakingWidget::setBackButtonVisibility(bool visible)
{
	m_backButton->setVisibility(visible);
}

void GroupMatchmakingWidget::setSettingsButtonVisibility(bool visible)
{
	m_settingsButton->setVisibility(visible);
}

void GroupMatchmakingWidget::refreshLocalization()
{
	if (!m_backButtonLocalizationKey.empty())
	{
		m_backButton->setText(m_buttonTextFormat, Localization::getWString(m_backButtonLocalizationKey));
	}

	if (!m_settingsButtonLocalizationKey.empty())
	{
		m_settingsButton->setText(m_buttonTextFormat, Localization::getWString(m_settingsButtonLocalizationKey));
	}

	refreshUI();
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
	//if player is in a group, show leave button
	if (Network::getInstance()->m_steamConnected)
	{
		const bool IsPlayerLobbyOwner = Network::getInstance()->getLobbyManager().getLobby().isLobbyOwner();
		const auto localId = Network::getInstance()->getSteamId();

		if (Network::getInstance()->getLobbyManager().getGroupInfo().isInGroup) {
			m_leaveGroup->setVisibility(true);
			m_leaveGroup->updateInteraction(dt);
			if (m_leaveGroup->isPressed() && m_leaveGroup->checkPlayingAnimation() == false) {
				Network::getInstance()->getLobbyManager().leaveGroupLobby();
				getFriends();
				getGroupMembers();
				m_leaveGroup->setPressed(false);
			}

			if (m_leaveGroup->isVisible() && m_leaveGroup->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
				m_leaveGroup->setPressed(true);
			}
		}
		else {
			m_leaveGroup->setVisibility(false);
		}
	}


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

	//Change color of button based on state for clarity
	if (m_windowGroup->isVisible()) {
		m_friendList->updateInteraction(dt);
		//m_createGroup->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Base);

		for (size_t i = 0; i < m_friends.size(); i++)
		{
			m_friends.at(i)->update(dt);
		}

		m_currentTimeFriendList += (float)dt;
		if (m_currentTimeFriendList >= m_updateFriendListInterval)
		{
			m_currentTimeFriendList = 0.0f;
			getFriends();
		}

	}


	if (m_barGroup->isVisible())
	{
		for (int i = 0; i < m_groupMembers.size(); i++)
		{
			if (m_groupMembers.at(i).avatarHitbox->checkMouseIntersection()) {
				m_groupMembers.at(i).background->setVisibility(true);
				m_groupMembers.at(i).name->setVisibility(true);
				//if host, show kick button
				//m_groupMembers.at(i).kickButton->setVisibility(true);
				//m_groupMembers.at(i).kickButton->updateInteraction(dt);
				/*
				if (localPlayerIsLobbyOwner) // only lobby owner can kick
				{
					m_groupMembers.at(i).kickButton->setVisibility(true);
					m_groupMembers.at(i).kickButton->updateInteraction(dt);

					if (m_groupMembers.at(i).kickButton->isPressed() && m_groupMembers.at(i).kickButton->checkPlayingAnimation() == false) {
						lobbyCom.requestKickPlayer(m_groupMembers.at(i).friendInfo->getSteamId());
					}
					else if (m_groupMembers.at(i).kickButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
						m_groupMembers.at(i).kickButton->setPressed(true);
					}
				}*/
			}
			else {
				m_groupMembers.at(i).background->setVisibility(false);
				m_groupMembers.at(i).name->setVisibility(false);
				//m_groupMembers.at(i).kickButton->setVisibility(false);
			}
		}

		//Update group members every 5 seconds
		m_currentTimeGroup += (float)dt;
		if (m_currentTimeGroup >= m_updateGroupMembersInterval)
		{
			m_currentTimeGroup = 0.0f;
			getGroupMembers();
		}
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

void GroupMatchmakingWidget::onEvent(const Event* e)
{
	UIComponent::onEvent(e);

	EventID id = e->getID();
	if (LocalizationChangedEvent::getEventID() == id)
	{
		refreshLocalization();
	}
}
