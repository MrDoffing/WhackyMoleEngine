#pragma once
#include "_UIWidgets.h"
#include "Network.h"

class FriendInfo
{
private:
	CSteamID m_steamId;
	std::wstring m_name;
public:
	FriendInfo(std::wstring name);
	FriendInfo(CSteamID steamId);
	bool isOnline();
	std::shared_ptr<Image> getFriendAvatar();
	std::wstring getName();
	CSteamID getSteamId() const;
};