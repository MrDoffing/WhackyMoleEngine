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
	//FriendGameInfo_t gameInfo;
	//SteamFriends()->GetFriendGamePlayed(m_steamId, &gameInfo);
	//bool isPlayingSameGame = (gameInfo.m_gameID == CGameID(SteamUtils()->GetAppID()));
	bool isPlayingSameGame = false;
	return isPlayingSameGame;
}

std::shared_ptr<Image> FriendInfo::getFriendAvatar()
{
	std::shared_ptr<Image> avatar = std::make_shared<Image>();
	int avatar_id = SteamFriends()->GetMediumFriendAvatar(m_steamId);
	uint32 width;
	uint32 height;

	if (!SteamUtils()->GetImageSize(avatar_id, &width, &height) && width > 0 && height > 0) {

		/*
		byte[] image = new byte[4 * (int)Width * (int)Height];
		SteamUtils()->GetImageRGBA(avatar_id, &image, (int)(width * height * 4));

		avatar = new Texture2D((int)width, (int)height, TextureFormat.RGBA32, false, true);
		avatar.LoadRawTextureData(image);
		*/
	}
	/*
	// See docs for when this is valid. Also for other sizes.
    int avatar_id = SteamFriends.GetMediumFriendAvatar(id);
    Texture2D avatar = null;
    if (!SteamUtils.GetImageSize(avatar_id, out uint width, out uint height)
            && width > 0
            && height > 0)
    {
        var image = new byte[width * height * 4];
        SteamUtils.GetImageRGBA(avatar_id, image, (int)(width * height * 4));
        avatar = new Texture2D((int)width, (int)height, TextureFormat.RGBA32, false, true);
        avatar.LoadRawTextureData(image);
        // Unity expects texture data to start from "bottom", so avatar
        // will be upside down. You could change the pixels here to fix it.

        avatar.Apply();
    }
    return avatar;
	*/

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
