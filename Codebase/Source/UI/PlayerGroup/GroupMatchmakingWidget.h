#pragma once
#include "_UIWidgets.h"
#include "FriendListItem.h"
#include "UIEvents.h"

// Will always automaticaly be placed in the bottom right, so no need to set position
class GroupMatchmakingWidget : public UIComponent
{
private:
	//const float2 m_groupWindowSize = float2(400.0f, 600.0f);
	//const float2 m_buttonSize = float2(150.0f, 50.0f);
	//const float2 m_groupWindowOffset = float2(0.0f, 25.0f);
	//const float2 m_toggleButtonSize = float2(250.0f, 50.0f);
	//const float2 m_leaveGroupButtonSize = float2(150.0f, 50.0f);
	//const float m_updateGroupMembersInterval = 1.0f;
	//const float m_updateFriendListInterval = 2.0f;

	//std::shared_ptr<UIGroup> m_UIRoot;
	//std::shared_ptr<UIGroup> m_groupListGroup;

	//std::shared_ptr<UIRectangle> m_window;
	//std::shared_ptr<UIButton> m_button;
	//std::shared_ptr<UIButton> m_toggleButton;
	//std::shared_ptr<Text> m_noFriendsOnline;
	//std::shared_ptr<UIButton> m_createGroupButton;
	//std::shared_ptr<UIButton> m_leaveGroupButton;
	//std::shared_ptr<Text> m_groupState;
	//std::shared_ptr<Text> m_numberOfGroupMembers;
	//std::vector<std::shared_ptr<Text>> m_groupMembers;
	// - - - -  - - - - - - -
	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<UIGroup> m_barGroup;
	std::shared_ptr<UIGroup> m_windowGroup;
	std::shared_ptr<UIGroup> m_friendListGroup;

	std::shared_ptr<UIRectangle> m_strip;
	std::shared_ptr<UIRectangle> m_playerBorder;
	std::shared_ptr<SVGLoader> m_playerIcon;
	std::shared_ptr<Image> m_playerAvatar;
	std::shared_ptr<UIButton> m_leaveGroup;
	std::shared_ptr<UIButton> m_createGroup;
	std::shared_ptr<SVGLoader> m_inviteIcon;
	std::shared_ptr<SVGLoader> m_hostIcon;
	const float m_buttonIndent = 5.0f;
	const float m_buttonSize = 45.0f;
	const float m_buttonPadding = 10.0f;
	const float m_buttonRoundness = 10.0f;
	const float m_buttonShadow = 5.0f;

	std::shared_ptr<UIShape> m_frame;
	std::shared_ptr<UIRectangle> m_window;
	std::shared_ptr<ScrollableContentList> m_friendList;
	std::vector<std::shared_ptr<FriendListItem>> m_friends;
	const float2 m_blockSize = float2(375.0f, 60.0f);
	const float m_blockPadding = 12.5f;

	struct GroupMember
	{
		std::shared_ptr<UIGroup> group; // contains all subcomponents
		std::shared_ptr<FriendInfo> friendInfo;
		std::shared_ptr<Image> avatar;
		std::shared_ptr<SVGLoader> picture;
		std::shared_ptr<UIRectangle> avatarHitbox;
		std::shared_ptr<UIRectangle> background;
		std::shared_ptr<Text> name;
		std::shared_ptr<UIButton> kickButton;
	};
	const float m_namePadding = 5.0f;
	const float m_nameFontSize = 18.0f;
	std::vector<GroupMember> m_groupMembers;

	const float m_updateGroupMembersInterval = 5.0f;
	const float m_updateFriendListInterval = 5.0f;

	std::shared_ptr<TextFormat> m_buttonTextFormat;
	std::shared_ptr<UIButton> m_backButton;
	std::shared_ptr<UIButton> m_settingsButton;
	const float m_utilityButtonHeight = 45.0f;
	const float m_utilityButtonTextPadding = 20.0f;
	const float m_utilityBarOffset = 10.0f;
	const float m_utilityPadding = 10.0f;
	const float m_utilityButtonShadow = 7.5f;
	const float m_utilityButtonRoundness = 10.0f;
	const float m_utilityButtonFontSize = 36.0f;

	const float m_stripHeight = 60.0f;
	const float2 m_hostIconSize = float2(50.0f, 50.0f);
	const float2 m_inviteIconSize = float2(50.0f, 50.0f);
	const float2 m_profilePictureIconSize = float2(50.0f, 50.0f);
	const float m_buttonSizeOffset = 10.0f;
	const float m_buttonOffset = 2.5f;

	const float2 m_windowSize = float2(450.0f, 600.0f);
	const float m_windowOffset = 50.0f;
	const float m_listPadding = 25.0f;
	const float m_frameHeight = 25.0f;

	int m_selectedButton = -1;
	bool m_stickInUse = false;

	// - - - -  - - - - - - -

	float m_currentTimeFriendList = 0.0f;
	float m_currentTimeGroup = 0.0f;

	std::wstring m_backButtonLocalizationKey;
	std::wstring m_settingsButtonLocalizationKey;

	void refreshUI() override;
	void getGroupMembers();
	void getFriends();
	std::wstring convertGroupStateToString(GroupState state);
	void refreshLocalization();

public:
	GroupMatchmakingWidget(UIPosition position = UIPosition());
	void setBackButtonText(std::wstring text);
	void setBackButtonLocalizationKey(const std::wstring& key);
	void setBackButtonVisibility(bool visible);
	void setSettingsButtonVisibility(bool visible);
	bool backButtonPressed();
	bool settingsButtonPressed();
	void update(float dt);
	void setInviteButtonVisibility(bool visible);
	bool checkMouseIntersection() override;
	void onEvent(const Event* e) override;
};

