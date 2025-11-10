#pragma once
#include "FriendInfo.h"
#include "_UIWidgets.h"

class FriendListItem : public UIComponent
{
private:
	const float m_updateOnlineStatusInterval = 2.0f;

	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<TextFormat> m_buttonFormat;
	std::shared_ptr<TextFormat> m_nameFormat;
	std::shared_ptr<TextFormat> m_statusFormat;
	const float m_buttonFontSize = 26.0f;
	const float m_nameFontSize = 22.0f;
	const float m_statusFontSize = 18.0f;

	const float2 m_blockSize = float2(375.0f, 60.0f);
	//float2 m_blockSize;
	const float m_roundness = 15.0f;
	const float m_textPadding = 7.5f;
	std::shared_ptr<UIRectangle> m_background;
	std::shared_ptr<SVGLoader> m_icon;
	std::shared_ptr<Image> m_avatar;
	std::shared_ptr<Text> m_name;
	std::shared_ptr<Text> m_status;
	std::shared_ptr<SVGLoader> m_inviteSent;
	std::shared_ptr<FriendInfo> m_friendInfo;
	std::shared_ptr<UIButton> m_invite;
	std::shared_ptr<UIButton> m_kick;
	const float2 m_inviteSVGSize = float2(50.0f, 27.5f);

	const float m_buttonIndent = 5.0f;
	const float m_buttonSize = 45.0f;
	const float m_buttonPadding = 10.0f;
	const float m_buttonRoundness = 10.0f;
	const float m_buttonShadow = 5.0f;

	CSteamID m_steamId;
	bool m_kicked = false;
	bool m_invited = false;
	bool m_inGroup = false;
public:
	enum Status
	{
		Online,
		Invited,
		Offline,
		InGroup,
		InGame, //Not used yet
	};

	Status m_state = Offline;

	FriendListItem(std::shared_ptr<FriendInfo> friendInfo, UIPosition position);
	void setStatus(Status status);
	Status getStatus() const;
	void refreshUI() override;
	void update(float dt);
	void toggleKickButton(bool visible);
	bool kickButtonPressed() const;
	bool inviteButtonPressed() const;
	bool inGroup() const;
	CSteamID getSteamId() const;
};

