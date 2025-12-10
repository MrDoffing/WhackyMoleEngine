#include "pch.h"
#include "FriendInfo.h"

FriendInfo::FriendInfo(std::wstring name)
{
	m_name = name;
}

FriendInfo::FriendInfo(CSteamID steamId) {
	m_steamId = steamId;
	m_name = getName();
}

bool FriendInfo::isOnline() {
	FriendGameInfo_t gameInfo;
	SteamFriends()->GetFriendGamePlayed(m_steamId, &gameInfo);
	bool isPlayingSameGame = (gameInfo.m_gameID == CGameID(SteamUtils()->GetAppID()));
	return isPlayingSameGame;
}

bool FriendInfo::loadFriendAvatar(CSteamID steamId, const std::shared_ptr<Image>& avatar) 
{
	if (avatar.get() == nullptr)
		return false; // no image

	if (!Network::getInstance()->m_steamConnected)
		return false; // steam not connected

	int avatar_id = SteamFriends()->GetMediumFriendAvatar(steamId);
	if (avatar_id == 0)
		return false; // empty avatar

	uint32 avatarWidth;
	uint32 avatarHeight;
	if (!SteamUtils()->GetImageSize(avatar_id, &avatarWidth, &avatarHeight) && avatarWidth > 0 && avatarHeight > 0)
		return false; // call failed

	std::vector<uint8> avatarImageRaw;
	avatarImageRaw.resize(4 * avatarWidth * avatarHeight);
	if (!SteamUtils()->GetImageRGBA(avatar_id, avatarImageRaw.data(), static_cast<int>(avatarImageRaw.size())))
		return false; // call failed

	if (!avatar->load(avatarImageRaw.data(), avatarWidth, avatarHeight))
		return false; // failed loading raw texture
	return true; // success
}

bool FriendInfo::loadFriendAvatar(const std::shared_ptr<Image>& avatar)
{
	return loadFriendAvatar(m_steamId, avatar);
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
