#pragma once
#include "Network.h"

class FriendInfo
{
private:
	CSteamID m_steamId;
public:

	FriendInfo(CSteamID steamId);
	bool isOnline();
	std::wstring getName();
	CSteamID getSteamId() const;
};