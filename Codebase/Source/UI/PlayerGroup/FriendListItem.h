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
	// - - - -  - - - - - - -
	std::shared_ptr<UIGroup> m_root;

	std::shared_ptr<UIRectangle> m_background;
	std::shared_ptr<UIRectangle> m_icon;
	std::shared_ptr<Text> m_name;
	std::shared_ptr<Text> m_status;
	std::shared_ptr<UIButton> m_invite;
	std::shared_ptr<UIButton> m_kick;

	CSteamID m_steamId;
	bool m_invited = false;
public:
	FriendListItem(std::shared_ptr<FriendInfo> friendInfo, UIPosition position);
	void refreshUI() override;
	void update(double dt);
	CSteamID getSteamId() const;
};

