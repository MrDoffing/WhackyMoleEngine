#pragma once
#include "_UIWidgets.h"
#include "FriendListItem.h"

class GroupMatchmakingWidget : public UIComponent
{
private:
	const float2 m_groupWindowSize = float2(400.0f, 600.0f);
	const float2 m_buttonSize = float2(150.0f, 50.0f);
	const float2 m_groupWindowOffset = float2(0.0f, 25.0f);
	const float2 m_toggleButtonSize = float2(250.0f, 50.0f);
	const float2 m_leaveGroupButtonSize = float2(150.0f, 50.0f);
	const float m_updateGroupMembersInterval = 1.0f;
	const float m_updateFriendListInterval = 2.0f;

	std::shared_ptr<UIGroup> m_UIRoot;
	std::shared_ptr<UIGroup> m_windowGroup;
	std::shared_ptr<UIGroup> m_friendListGroup;
	std::shared_ptr<UIGroup> m_groupListGroup;
	std::shared_ptr<UIGroup> m_groupMembersGroup;

	std::shared_ptr<UIRectangle> m_window;
	std::shared_ptr<UIButton> m_button;
	std::shared_ptr<UIButton> m_toggleButton;
	std::shared_ptr<ScrollableList> m_friendList;
	std::shared_ptr<Text> m_noFriendsOnline;
	std::shared_ptr<UIButton> m_createGroupButton;
	std::shared_ptr<UIButton> m_leaveGroupButton;
	std::shared_ptr<Text> m_groupState;
	std::shared_ptr<Text> m_numberOfGroupMembers;
	std::vector<std::shared_ptr<Text>> m_groupMembers;
	std::vector<std::shared_ptr<FriendInfo>> m_friends;
	// - - - -  - - - - - - -
	std::shared_ptr<UIGroup> m_root;

	std::shared_ptr<UIRectangle> m_strip;
	std::shared_ptr<UIRectangle> m_playerBorder;
	std::shared_ptr<UIRectangle> m_playerIcon;
	std::shared_ptr<UIButton> m_createGroup;
	const float m_stripHeight = 60.0f;
	const float2 m_iconSize = float2(50.0f, 50.0f);
	const float m_buttonOffset = 2.5f;
	// - - - -  - - - - - - -

	float m_currentTimeFriendList = 0.0f;
	float m_currentTimeGroup = 0.0f;

	void updateWidgets(double dt);
	void refreshUI() override;
	void getFriends();
	std::wstring convertGroupStateToString(GroupState state);

public:
	GroupMatchmakingWidget(UIPosition position = UIPosition());

	void update(double dt);
	bool checkMouseIntersection() override;
};

