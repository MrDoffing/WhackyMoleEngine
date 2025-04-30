#pragma once
#include "DataStream.h"
#include "isteammatchmaking.h"
#include "TeamVariables.h"
#include "NetworkUtility.h"
#include "TeamVariables.h"

typedef CSteamID CLobbyID;

enum LobbyState {
	Setup,
	Countdown,
	Connecting,
	InGame
};

struct LobbySettings
{
	bool lockedSettings = false;
	int gameTime = 10;
	int pointsGoal = 100;	//Default value only used for sandbox, gets overwritten everywhere else.
	int wormCount = 1;
	int mineralDensity = 12;
	float mapsize = 20;
	int hotSpotFrequency = 60;
	int powerUpFrequency = 30;
	uint32_t seed = rand();
	GameModeType gamemode = GameModeType::FFA8P;
	size_t playerCapacity = 0;
	bool isTeams() const { return gamemode == GameModeType::Teams2 || gamemode == GameModeType::Teams4; }
};
//--lobbySettings
inline DataStream& operator << (DataStream& packet, const LobbySettings& data)
{
	packet << data.lockedSettings;
	packet << data.gameTime;
	packet << data.pointsGoal;
	packet << data.wormCount;
	packet << data.mineralDensity;
	packet << data.mapsize;
	packet << data.hotSpotFrequency;
	packet << data.powerUpFrequency;
	packet << data.seed;
	packet << (uint8_t)data.gamemode;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, LobbySettings& data)
{
	packet >> data.lockedSettings;
	packet >> data.gameTime;
	packet >> data.pointsGoal;
	packet >> data.wormCount;
	packet >> data.mineralDensity;
	packet >> data.mapsize;
	packet >> data.hotSpotFrequency;
	packet >> data.powerUpFrequency;
	packet >> data.seed;
	packet.extract(&data.gamemode, sizeof(uint8_t));
	return packet;
}
inline bool operator!=(const LobbySettings& left, const LobbySettings& right)
{
	bool different = false;
	if (left.lockedSettings != right.lockedSettings ||
		left.gameTime != right.gameTime ||
		left.mapsize != right.mapsize ||
		left.hotSpotFrequency != right.hotSpotFrequency ||
		left.powerUpFrequency != right.powerUpFrequency ||
		left.mineralDensity != right.mineralDensity ||
		left.pointsGoal != right.pointsGoal ||
		left.wormCount != right.wormCount ||
		left.seed != right.seed ||
		left.gamemode != right.gamemode)
	{
		different = true;
	}
	return different;
}

struct LobbyPlayerInfo {
	CSteamID m_steamId;
	bool m_isBot = false;
	std::wstring m_name;
	bool m_readyState = false;
	int m_teamIndex = -1;
	TeamVariables::ColorType m_playerColor;
	PlayerLoadoutInfo m_loadout;
	LobbyPlayerInfo(CSteamID steamID = k_steamIDNil) : m_steamId(steamID), m_playerColor(), m_loadout() {}
};

struct LobbyTeamInfo {
	TeamVariables::ColorType m_teamColor = TeamVariables::ColorType::Black;
	std::wstring m_teamName;
	std::vector<CSteamID> m_players;
};

struct LobbyBotInfo {
	std::wstring m_name;
	int m_teamIndex = -1;
	TeamVariables::ColorType m_botColor = TeamVariables::ColorType::Black;
};
inline DataStream& operator <<(DataStream& packet, const LobbyBotInfo& data)
{
	return packet << data.m_name << data.m_teamIndex;
}
inline DataStream& operator >>(DataStream& packet, LobbyBotInfo& data)
{
	return packet >> data.m_name >> data.m_teamIndex;
}

struct LobbyCreationInfo
{
	std::wstring name = L"Lobby";
	size_t playerCapacity = 8;
	bool isPrivate = false;
	bool isCustom = true;
	GameModeType gamemode = GameModeType::FFA8P;
};
inline DataStream& operator << (DataStream& packet, const LobbyCreationInfo& data)
{
	packet << data.name;
	packet << data.playerCapacity;
	packet << data.isPrivate;
	packet << data.isCustom;
	packet << (uint8_t)data.gamemode;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, LobbyCreationInfo& data)
{
	packet >> data.name;
	packet >> data.playerCapacity;
	packet >> data.isPrivate;
	packet >> data.isCustom;
	uint8_t gamemode;
	packet >> gamemode;
	data.gamemode = (GameModeType)gamemode;
	return packet;
}

struct MatchmakingFilterSettings {
	std::bitset<(size_t)GameModeType::LENGTH> m_gamemodeFilter; // true bit represents desired gamemode to search for

	MatchmakingFilterSettings() {
		// all gamemodes are set to true, except for None
		for (size_t i = 0; i < m_gamemodeFilter.size(); i++)
			m_gamemodeFilter[i] = true;
		m_gamemodeFilter[(size_t)GameModeType::None] = false;
	}
};

struct DataPair {
	std::string key;
	std::string value;
};
struct DataDictionary {
	std::vector<DataPair> data;

	std::string getValueFromKey(std::string key) const {
		for (size_t i = 0; i < data.size(); i++)
		{
			if (data[i].key == key)
				return data[i].value;
		}
		return ""; // key not found
	}
	int getValueFromKey_asInt(std::string key, int defaultValue = 0) const {
		std::string value = getValueFromKey(key);
		int out;
		if (key == "")
			out = defaultValue;
		else
			out = std::atoi(value.c_str());
		return out;
	}
	bool getValueFromKey_asBool(std::string key, bool defaultValue = false) const {
		std::string value = getValueFromKey(key);
		bool out;
		if (key == "")
			out = defaultValue;
		else
			out = (bool)std::atoi(value.c_str());
		return out;
	}
	float getValueFromKey_asFloat(std::string key, float defaultValue = 0.f) const {
		std::string value = getValueFromKey(key);
		float out;
		if (key == "")
			out = defaultValue;
		else
			out = (float)std::atof(value.c_str());
		return out;
	}
};
/* Unused struct. Currrently not using lobby member data. */
//struct MemberInfo {
//	CSteamID memberId;
//	DataDictionary data;
//};
struct LobbyInfo {
	CSteamID owner = k_steamIDNil;
	int playerCount = 0;
	int playerCapacity = 0;
	CSteamID gameServer = k_steamIDNil;

	DataDictionary dataDictionary;
};

inline DataDictionary ExtractLobbyData(CSteamID lobbyID)
{
	DataDictionary dictionary;
	int nData = SteamMatchmaking()->GetLobbyDataCount(lobbyID);
	char key[k_nMaxLobbyKeyLength];
	char value[k_cubChatMetadataMax];
	dictionary.data.reserve(nData);
	for (int i = 0; i < nData; ++i)
	{
		bool bSuccess = SteamMatchmaking()->GetLobbyDataByIndex(lobbyID, i, key, k_nMaxLobbyKeyLength, value, k_cubChatMetadataMax);
		if (bSuccess)
			dictionary.data.push_back({ std::string(key), std::string(value) });
	}
	return dictionary;
}
inline DataDictionary ExtractMemberData(CSteamID lobbyID, CSteamID memberId)
{
	DataDictionary dictionary;
	std::vector<std::string> keys = {
		"ready",
		"",
	};
	for (std::string iKey : keys)
	{
		const char* key = iKey.c_str();
		const char* value = SteamMatchmaking()->GetLobbyMemberData(lobbyID, memberId, key);
		if (value != NULL) {
			dictionary.data.push_back({ std::string(key), std::string(value) });
		}
	}
	return dictionary;
}