#pragma once
#include "DataStream.h"
#include "isteammatchmaking.h"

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
	bool teams = false;
	int playerCapacity = 0;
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
	packet << data.teams;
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
	packet >> data.teams;
	return packet;
}
inline bool operator!=(LobbySettings& left, LobbySettings& right)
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
		left.teams != right.teams)
	{
		different = true;
	}
	return different;
}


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