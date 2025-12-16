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
	static bool loadFriendAvatar(CSteamID steamId, const std::shared_ptr<Image>& avatar);
	bool loadFriendAvatar(const std::shared_ptr<Image>& avatar);
	std::wstring getName();
	CSteamID getSteamId() const;
};