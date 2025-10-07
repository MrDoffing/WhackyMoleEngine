#pragma once
#include "_UIWidgets.h"
#include "Network.h"

class FriendInfo
{
private:
	CSteamID m_steamId;
public:
	FriendInfo(CSteamID steamId);
	bool isOnline();
	std::shared_ptr<Image> getFriendAvatar();
	std::wstring getName();
	CSteamID getSteamId() const;
};