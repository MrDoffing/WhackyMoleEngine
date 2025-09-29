#pragma once
#include "DataStream.h"
#include "isteammatchmaking.h"
#include "TeamVariables.h"
#include "NetworkUtility.h"
#include "TeamVariables.h"

typedef CSteamID CLobbyID;

enum class LobbyType {
	Group,
	Match
};

enum LobbyState {
	Setup,
	Countdown,
	Connecting,
	InGame
};

struct MatchmakingFilterSettings {
	std::bitset<(size_t)GameModeType::LENGTH> m_gamemodeFilter; // true bit represents desired gamemode to search for

	MatchmakingFilterSettings() {
		// all gamemodes are set to true, except for None
		for (size_t i = 0; i < m_gamemodeFilter.size(); i++)
			m_gamemodeFilter[i] = true;
		m_gamemodeFilter[(size_t)GameModeType::None] = false;
	}
};

struct LobbySettings
{
	bool settingLocked = true;
	int gameTime = 10;
	int pointsGoal = 100;	//Default value only used for sandbox, gets overwritten everywhere else.
	int numberOfCarts = 2;
	int pointsPerCart = 20;
	int wormCount = 3;
	int mineralDensity = 12;
	float mapsize = 20;
	int hotSpotFrequency = 60;
	int powerUpFrequency = 30;
	uint32_t seed = rand();
	GameModeType gamemode = GameModeType::FFA8P;
	bool isTeams() const { return gamemode == GameModeType::Teams2 || gamemode == GameModeType::Teams4; }
};
//--lobbySettings
inline DataStream& operator << (DataStream& packet, const LobbySettings& data)
{
	packet << data.settingLocked;
	packet << data.gameTime;
	packet << data.pointsGoal;
	packet << data.numberOfCarts;
	packet << data.pointsPerCart;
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
	packet >> data.settingLocked;
	packet >> data.gameTime;
	packet >> data.pointsGoal;
	packet >> data.numberOfCarts;
	packet >> data.pointsPerCart;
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
	if (left.settingLocked != right.settingLocked ||
		left.gameTime != right.gameTime ||
		left.mapsize != right.mapsize ||
		left.hotSpotFrequency != right.hotSpotFrequency ||
		left.powerUpFrequency != right.powerUpFrequency ||
		left.mineralDensity != right.mineralDensity ||
		left.pointsGoal != right.pointsGoal ||
		left.numberOfCarts != right.numberOfCarts ||
		left.pointsPerCart != right.pointsPerCart ||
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
	TeamVariables::ColorType m_teamColor = TeamVariables::ColorType::Grey;
	std::wstring m_teamName;
	std::vector<CSteamID> m_players;
};

struct SyncTeamsData {
	TeamVariables::ColorType m_teamColor = TeamVariables::ColorType::Grey;
	std::wstring m_teamName;
};
inline DataStream& operator <<(DataStream& packet, const SyncTeamsData& data)
{
	return packet << data.m_teamColor << data.m_teamName;
}
inline DataStream& operator >>(DataStream& packet, SyncTeamsData& data)
{
	return packet >> data.m_teamColor >> data.m_teamName;
}

struct SyncBotsData {
	std::wstring m_name;
	int m_teamIndex = -1;
	PlayerLoadoutInfo m_loadout;
};
inline DataStream& operator <<(DataStream& packet, const SyncBotsData& data)
{
	return packet << data.m_name << data.m_teamIndex << data.m_loadout;
}
inline DataStream& operator >>(DataStream& packet, SyncBotsData& data)
{
	return packet >> data.m_name >> data.m_teamIndex >> data.m_loadout;
}

struct SyncMembersData {
	CSteamID m_steamId;
	bool m_readyState = false;
	int m_teamIndex = -1;
	TeamVariables::ColorType m_teamColor;
	PlayerLoadoutInfo m_loadout;
};
inline DataStream& operator <<(DataStream& packet, const SyncMembersData& data)
{
	return packet << data.m_steamId.ConvertToUint64() << data.m_readyState << data.m_teamIndex << data.m_teamColor << data.m_loadout;
}
inline DataStream& operator >>(DataStream& packet, SyncMembersData& data)
{
	uint64 steamId;
	packet >> steamId;
	data.m_steamId = CSteamID(steamId);
	return packet >> data.m_readyState >> data.m_teamIndex >> data.m_teamColor >> data.m_loadout;
}

struct LobbyCreationInfo
{
	std::wstring name = L"Lobby";
	bool isPrivate = false;
	bool isCustom = true; // quickmatch(matchmaking) or custom match
	bool isLockedSettings = true;
	GameModeType gamemode = GameModeType::FFA8P;
};
inline DataStream& operator << (DataStream& packet, const LobbyCreationInfo& data)
{
	packet << data.name;
	packet << data.isPrivate;
	packet << data.isCustom;
	packet << data.isLockedSettings;
	packet << (uint8_t)data.gamemode;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, LobbyCreationInfo& data)
{
	packet >> data.name;
	packet >> data.isPrivate;
	packet >> data.isCustom;
	packet >> data.isLockedSettings;
	uint8_t gamemode;
	packet >> gamemode;
	data.gamemode = (GameModeType)gamemode;
	return packet;
}

struct DataPair {
	std::string key;
	std::string value;
};
struct DataDictionary {
	std::vector<DataPair> data;

	bool getValueFromKey(std::string key, std::string& value) const {
		for (size_t i = 0; i < data.size(); i++)
		{
			if (data[i].key == key) {
				value = data[i].value;
				return true;
			}
		}
		return false; // key not found
	}
	std::string getValueFromKey(std::string key) const {
		for (size_t i = 0; i < data.size(); i++)
		{
			if (data[i].key == key)
				return data[i].value;
		}
		return ""; // key not found
	}
	int getValueFromKey_asInt(std::string key, int defaultValue = 0) const {
		std::string value;
		if (getValueFromKey(key, value)) {
			return std::atoi(value.c_str());
		}
		else {
			return defaultValue; // key not found, return default value
		}
	}
	bool getValueFromKey_asBool(std::string key, bool defaultValue = false) const {
		std::string value;
		if (getValueFromKey(key, value)) {
			return (bool)std::atoi(value.c_str());
		}
		else {
			return defaultValue; // key not found, return default value
		}
	}
	float getValueFromKey_asFloat(std::string key, float defaultValue = 0.f) const {
		std::string value;
		if (getValueFromKey(key, value)) {
			return (float)std::atof(value.c_str());
		}
		else {
			return defaultValue; // key not found, return default value
		}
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

struct LobbyBasic {
	LobbySettings m_lobbySettings;

	std::vector<LobbyPlayerInfo> m_lobbyPlayers;
	std::vector<LobbyPlayerInfo> m_botPlayers;
	std::vector<LobbyTeamInfo> m_lobbyTeams;

	std::vector<SyncMembersData> getSyncMemberInfo() const {
		std::vector<SyncMembersData> members;
		for (const LobbyPlayerInfo& player : m_lobbyPlayers)
		{
			SyncMembersData info;
			info.m_steamId = player.m_steamId;
			info.m_teamIndex = player.m_teamIndex;
			info.m_teamColor = player.m_playerColor;
			info.m_readyState = player.m_readyState;
			info.m_loadout = player.m_loadout;
			members.push_back(info);
		}
		return members;
	}
	std::vector<SyncTeamsData> getSyncTeamInfo() const {
		std::vector<SyncTeamsData> teams;
		for (const LobbyTeamInfo& teamInfo : m_lobbyTeams)
		{
			SyncTeamsData info;
			info.m_teamColor = teamInfo.m_teamColor;
			info.m_teamName = teamInfo.m_teamName;
			teams.push_back(info);
		}
		return teams;
	}
	std::vector<SyncBotsData> getSyncBotInfo() const {
		std::vector<SyncBotsData> bots;
		for (const LobbyPlayerInfo& player : m_botPlayers)
		{
			SyncBotsData info;
			info.m_name = player.m_name;
			info.m_teamIndex = player.m_teamIndex;
			info.m_loadout = player.m_loadout;
			bots.push_back(info);
		}
		return bots;
	}

	std::vector<LobbyPlayerInfo> getAllPlayers() const
	{
		std::vector<LobbyPlayerInfo> players;
		players.reserve(m_lobbyPlayers.size() + m_botPlayers.size());
		for (auto& player : m_lobbyPlayers)
			players.push_back(player);
		for (auto& player : m_botPlayers)
			players.push_back(player);
		return players;
	}
	LobbyPlayerInfo* getLobbyPlayer(CSteamID steamId)
	{
		for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
		{
			if (m_lobbyPlayers[i].m_steamId == steamId)
			{
				return &m_lobbyPlayers[i];
			}
		}
		return nullptr;
	}

	bool isLobbyFull() const {
		const size_t nrOfPlayers = m_lobbyPlayers.size() + m_botPlayers.size();
		const GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode];
		return nrOfPlayers >= gamemodeInfo.playerCapacity;
	}
	bool isTeamFull(int teamIndex) const {
		size_t nrOfPlayersInTeam = 0;
		for (const LobbyPlayerInfo& info : m_lobbyPlayers)
			if (info.m_teamIndex == teamIndex)
				nrOfPlayersInTeam++;
		for (const LobbyPlayerInfo& info : m_botPlayers)
			if (info.m_teamIndex == teamIndex)
				nrOfPlayersInTeam++;
		const GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode];
		return nrOfPlayersInTeam >= gamemodeInfo.teamCapacity;
	}

	bool removeBotsIfOverflowing() {
		const size_t nrOfPlayers = m_lobbyPlayers.size() + m_botPlayers.size();
		const GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode];
		if (nrOfPlayers >= gamemodeInfo.playerCapacity) {
			// too many players
			// remove bots
			int nrOfBotsToRemove = (int)nrOfPlayers - (int)gamemodeInfo.playerCapacity;
			while (nrOfBotsToRemove > 0 && !m_botPlayers.empty())
				removeBot(m_botPlayers[0].m_name);
		}
		return nrOfPlayers != m_lobbyPlayers.size() + m_botPlayers.size();
	}

	void addPlayer(const LobbyPlayerInfo& player) {
		if (player.m_isBot) {
			m_botPlayers.push_back(player);
		}
		else {
			m_lobbyPlayers.push_back(player);
			if (player.m_teamIndex >= 0 && player.m_teamIndex < m_lobbyTeams.size())
				m_lobbyTeams[player.m_teamIndex].m_players.push_back(player.m_steamId);
		}
		removeBotsIfOverflowing();
	}
	bool addPlayer(CSteamID steamId) {
		if (!isLobbyFull()) {
			int teamIndex = 0;
			TeamVariables::ColorType teamColor;
			getTeamForNewPlayer(teamIndex, teamColor);
			LobbyPlayerInfo playerInfo(steamId);
			playerInfo.m_isBot = false;
			playerInfo.m_readyState = false;
			playerInfo.m_teamIndex = teamIndex;
			playerInfo.m_playerColor = teamColor;
			playerInfo.m_name = L""; // Name will be set later
			addPlayer(playerInfo);
			return true;
		}
		return false;
	}
	void removePlayer(CSteamID steamId) {
		auto playerIter = std::find_if(m_lobbyPlayers.begin(), m_lobbyPlayers.end(), [=](const LobbyPlayerInfo& data) { return data.m_steamId == steamId; });
		if (playerIter != m_lobbyPlayers.end()) {
			int teamIndex = playerIter->m_teamIndex;
			if (teamIndex >= 0 && teamIndex < m_lobbyTeams.size()) {
				std::vector<CSteamID>& playersInTeam = m_lobbyTeams[teamIndex].m_players;
				auto teamIter = std::find_if(playersInTeam.begin(), playersInTeam.end(), [=](CSteamID id) { return id == steamId; });
				if (teamIter != playersInTeam.end()) {
					playersInTeam.erase(teamIter);
				}
			}
			m_lobbyPlayers.erase(playerIter);
		}
	}
	static std::vector<std::string> createBotNameList()
	{
		std::vector<char> firstLetters = {
			//'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P','Q','R','S','T','U','V','W','X','Y','Z'
			'B','C','D','F','G','H','J','K','L','M','N','P','R','S','T','V','W','Z'
		};
		std::vector<char> middleLetters = {
			//'a','b','c','d','e','f','g','h','i','j','k','l','m','n','o','p','q','r','s','t','u','v','w','x','y','z'
			'b','d','f','g','l','m','n','p','r','s','t','z'
		};
		std::vector<std::string> banList = { // might add inappriopriate names here :)
			"Larry",
			"Daddy",
			"Fappy",
			"Faggy",
		};
		std::vector<std::string> uniqueNames = {
			"Yrral"
		};
		std::vector<std::string> names;
		names.reserve(firstLetters.size() * middleLetters.size() + uniqueNames.size() - banList.size());
		// generate names from pattern
		for (size_t iF = 0; iF < firstLetters.size(); iF++)
		{
			for (size_t iM = 0; iM < middleLetters.size(); iM++)
			{
				std::string name = firstLetters[iF] + std::string("a") + middleLetters[iM] + middleLetters[iM] + std::string("y");
				// check if in ban list
				bool inBanList = false;
				for (size_t iB = 0; iB < banList.size(); iB++)
				{
					if (banList[iB] == name) {
						inBanList = true;
						break;
					}
				}
				if (!inBanList)
					names.push_back(name);
			}
		}
		// add unique names
		for (size_t i = 0; i < uniqueNames.size(); i++)
			names.push_back(uniqueNames[i]);

		return names;
	}
	std::wstring getRandomBotName() const {
		size_t nrOfBots = m_botPlayers.size();
		std::wstring retName = L"BOT" + std::to_wstring(nrOfBots); // default name if failed finding name
		static std::vector<std::string> s_botNames = createBotNameList(); // Create once
		std::vector<std::string> botNames = s_botNames; // editable copy
		while (botNames.size() > 0)
		{
			size_t randIdx = rand() % botNames.size(); // random index in list
			std::wstring name = str2wstr(botNames[randIdx]);
			auto iter = std::find_if(m_botPlayers.begin(), m_botPlayers.end(), [name](const LobbyPlayerInfo& bot) { return bot.m_isBot && bot.m_name == name; });
			if (iter == m_botPlayers.end()) {
				// name not taken, use it
				retName = name;
				break;
			}
			else {
				// name already taken
				botNames.erase(botNames.begin() + randIdx); // remove name from list.
			}
		}
		return retName;
	}
	void addBot(std::wstring name, int teamIndex, TeamVariables::ColorType teamColor, PlayerLoadoutInfo loadout = PlayerLoadoutInfo()) {
		LobbyPlayerInfo newBot = LobbyPlayerInfo(k_steamIDNil);
		newBot.m_readyState = true;
		newBot.m_isBot = true;
		newBot.m_name = name;
		newBot.m_teamIndex = teamIndex;
		newBot.m_playerColor = teamColor;
		newBot.m_loadout = loadout;

		addPlayer(newBot);
	}
	void removeBot(std::wstring botName) {
		auto iter = std::find_if(m_botPlayers.begin(), m_botPlayers.end(), [botName](const LobbyPlayerInfo& bot) { return bot.m_isBot && bot.m_name == botName; });
		if (iter != m_botPlayers.end()) {
			m_botPlayers.erase(iter);
		}
	}
	void setBots(const std::vector<SyncBotsData>& bots) {
		m_botPlayers.clear();
		// add all bots with valid teams
		for (const SyncBotsData& botInfo : bots)
		{
			int teamIdx = botInfo.m_teamIndex;
			const bool invalidTeamIdx = (teamIdx < 0 || teamIdx >= m_lobbyTeams.size());
			if (!invalidTeamIdx) {
				addBot(botInfo.m_name, teamIdx, m_lobbyTeams[teamIdx].m_teamColor, botInfo.m_loadout);
			}
		}
		// add all bots with invalid teams
		for (const SyncBotsData& botInfo : bots)
		{
			int teamIdx = botInfo.m_teamIndex;
			const bool invalidTeamIdx = (teamIdx < 0 || teamIdx >= m_lobbyTeams.size());
			if (invalidTeamIdx) {
				// get new team for bot
				int newTeamIdx;
				TeamVariables::ColorType newTeamColor;
				getTeamForNewPlayer(newTeamIdx, newTeamColor);
				addBot(botInfo.m_name, newTeamIdx, newTeamColor, botInfo.m_loadout);
			}
		}
	}

	void setupLobbyTeams() {
		m_lobbyTeams.clear();
		GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode];
		m_lobbyTeams.resize(gamemodeInfo.teamCapacity);
		std::vector<TeamVariables::ColorType> teamColors;
		for (size_t i = 0; i < TeamVariables::MAX_COLORS; i++)
			teamColors.push_back((TeamVariables::ColorType)i);
		std::vector<std::wstring> teamNames = TeamVariables::teamNames;
		for (size_t i = 0; i < m_lobbyTeams.size(); i++)
		{
			int randColIdx = rand() % teamColors.size();
			m_lobbyTeams[i].m_teamColor = teamColors[randColIdx];
			teamColors.erase(teamColors.begin() + randColIdx);

			int randNameIdx = rand() % teamNames.size();
			m_lobbyTeams[i].m_teamName = teamNames[randNameIdx];
			teamNames.erase(teamNames.begin() + randNameIdx);
		}
	}

	void getTeamForNewPlayer(int& team, TeamVariables::ColorType& color) const {
		/*
		* Get team with fewest members
		*/
		const std::vector<LobbyPlayerInfo> players = getAllPlayers();
		std::vector<int> headCount;
		headCount.resize(m_lobbyTeams.size());
		for (auto player : players)
		{
			if (player.m_teamIndex != -1)
				headCount[player.m_teamIndex]++;
		}
		int fewestTeam = -1;
		for (size_t iTeam = 0; iTeam < headCount.size(); iTeam++)
		{
			if (fewestTeam == -1 || headCount[iTeam] < headCount[fewestTeam])
				fewestTeam = (int)iTeam;
		}
		team = fewestTeam;
		color = m_lobbyTeams[fewestTeam].m_teamColor;
	}

	void setTeams(const std::vector<SyncTeamsData>& teams) {
		m_lobbyTeams.clear();
		for (const SyncTeamsData& team : teams)
		{
			LobbyTeamInfo teamInfo;
			teamInfo.m_teamColor = team.m_teamColor;
			teamInfo.m_teamName = team.m_teamName;
			m_lobbyTeams.push_back(teamInfo);
		}
		// Reinsert players into teams
		for (LobbyPlayerInfo& player : m_lobbyPlayers)
		{
			const bool idxOutOfRange = (player.m_teamIndex < 0 || player.m_teamIndex >= m_lobbyTeams.size());
			if (idxOutOfRange) {
				// Fix new team for player and try to keep color
				const TeamVariables::ColorType desiredColor = player.m_playerColor;
				int newTeamIdx;
				TeamVariables::ColorType newTeamColor;
				getTeamForNewPlayer(newTeamIdx, newTeamColor);
				player.m_teamIndex = newTeamIdx;
				player.m_playerColor = newTeamColor;
				if (newTeamColor != desiredColor) {
					// swap to keep color
					swapColorToTeam(newTeamIdx, desiredColor);
				}
			}
			m_lobbyTeams[player.m_teamIndex].m_players.push_back(player.m_steamId);
		}
	}
	void setTeamName(int teamIdx, std::wstring teamName) {
		if (teamIdx >= 0 && teamIdx < m_lobbyTeams.size())
			m_lobbyTeams[teamIdx].m_teamName = teamName;
	}
	void setTeamColor(int teamIdx, TeamVariables::ColorType color) {
		if (teamIdx >= 0 && teamIdx < m_lobbyTeams.size()) {
			LobbyTeamInfo& teamInfo = m_lobbyTeams[teamIdx];
			teamInfo.m_teamColor = color;
			// fix colors for players
			for (LobbyPlayerInfo& player : m_lobbyPlayers) {
				if (player.m_teamIndex == teamIdx)
					player.m_playerColor = color;
			}
			for (LobbyPlayerInfo& player : m_botPlayers) {
				if (player.m_teamIndex == teamIdx)
					player.m_playerColor = color;
			}
		}
	}
	bool swapColorToTeam(int teamIdx, TeamVariables::ColorType requestedColor) {
		if (teamIdx < 0 || teamIdx >= (int)m_lobbyTeams.size())
			return false;
		LobbyTeamInfo& requestedTeam = m_lobbyTeams[teamIdx];
		auto teamIter = std::find_if(m_lobbyTeams.begin(), m_lobbyTeams.end(), [=](const LobbyTeamInfo& info) { return info.m_teamColor == requestedColor; });
		int teamIndex = (int)(teamIter - m_lobbyTeams.begin());
		const std::vector<LobbyPlayerInfo> players = getAllPlayers();
		auto playerIter = std::find_if(players.begin(), players.end(), [=](const LobbyPlayerInfo& info) { return info.m_teamIndex == teamIndex; });
		bool isColorUnused = (playerIter == players.end());
		if (isColorUnused) {
			if (teamIter != m_lobbyTeams.end()) { // if team has color (empty team with no players)
				// switch color
				setTeamColor(teamIndex, requestedTeam.m_teamColor);
			}
			setTeamColor(teamIdx, requestedColor);
		}
		return isColorUnused; // was color updated
	}
	bool setTeamForPlayer(CSteamID steamId, int teamIndex) {
		if (isTeamFull(teamIndex))
			return false;
		LobbyPlayerInfo* playerInfo = getLobbyPlayer(steamId);
		if (playerInfo) {
			// remove from previous team
			if (playerInfo->m_teamIndex != -1) {
				std::vector<CSteamID>& players = m_lobbyTeams[playerInfo->m_teamIndex].m_players;
				auto playerIter = std::find_if(players.begin(), players.end(), [=](const CSteamID& id) { return id == steamId; });
				if (playerIter != players.end())
					players.erase(playerIter);
			}
			// set player
			playerInfo->m_teamIndex = teamIndex;
			playerInfo->m_playerColor = m_lobbyTeams[teamIndex].m_teamColor;
			// append to team
			m_lobbyTeams[teamIndex].m_players.push_back(steamId);
			return true;
		}
		return false;
	}

	bool isPlayersReady() const {
		bool allReady = true;
		for (const LobbyPlayerInfo& player : m_lobbyPlayers)
			allReady &= player.m_readyState;
		return allReady;
	}

	bool setLobbySettings(const LobbySettings& settings, bool& gamemodeChanged) {
		GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)settings.gamemode];
		size_t numberOfPlayers = m_lobbyPlayers.size(); // only check real players (will remove bots if overflowing)
		bool validSettings = (settings.gamemode != GameModeType::None && numberOfPlayers <= gamemodeInfo.playerCapacity);
		if (validSettings) {
			gamemodeChanged = (settings.gamemode != m_lobbySettings.gamemode);
			m_lobbySettings = settings;
			if (gamemodeChanged) {
				setupLobbyTeams();
				removeBotsIfOverflowing();
			}
		}
		else {
			gamemodeChanged = false;
		}
		return validSettings;
	}

	void clear() {
		m_lobbySettings = LobbySettings();
		m_lobbyPlayers.clear();
		m_botPlayers.clear();
		m_lobbyTeams.clear();
	}
};