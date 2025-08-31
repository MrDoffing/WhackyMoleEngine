#include "pch.h"
#include "FriendInfo.h"

FriendInfo::FriendInfo(CSteamID steamId) {
	m_steamId = steamId;
}

bool FriendInfo::isOnline() {
	FriendGameInfo_t gameInfo;
	SteamFriends()->GetFriendGamePlayed(m_steamId, &gameInfo);
	bool isPlayingSameGame = (gameInfo.m_gameID == CGameID(SteamUtils()->GetAppID()));
	return isPlayingSameGame;
}

std::wstring FriendInfo::getName() {
	const char* utf8Name = SteamFriends()->GetFriendPersonaName(m_steamId);

	// Convert UTF-8 -> UTF-16 (wstring)
	int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, utf8Name, -1, nullptr, 0);
	std::wstring wstr(sizeNeeded - 1, 0);
	MultiByteToWideChar(CP_UTF8, 0, utf8Name, -1, &wstr[0], sizeNeeded);

	return wstr;
}

CSteamID FriendInfo::getSteamId() const {
	return m_steamId;
}
