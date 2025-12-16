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
static std::string LobbyStateAsString(LobbyState state) {
	switch (state)
	{
	case Setup: return "Setup";
	case Countdown: return "Countdown";
	case Connecting: return "Connecting";
	case InGame: return "InGame";
	default: return "";
	}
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

struct LobbySettings
{
	bool settingLocked = true;
	int gameTime = 10;
	int pointsGoal = 100;	//Default value only used for sandbox, gets overwritten everywhere else.
	int numberOfCarts = 2;
	int pointsPerCart = 20;
	int cartRespawnTime = 30;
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
	packet << data.cartRespawnTime;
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
	packet >> data.cartRespawnTime;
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
		left.cartRespawnTime != right.cartRespawnTime ||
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

	bool operator==(const LobbyTeamInfo& other) const { return m_teamColor == other.m_teamColor && m_teamName == other.m_teamName; }
};
inline DataStream& operator << (DataStream& packet, const LobbyTeamInfo& data)
{
	packet << (int)data.m_teamColor;
	packet << data.m_teamName;
	packet << data.m_players.size();
	for (CSteamID id : data.m_players)
		packet << id.ConvertToUint64();
	return packet;
}
inline DataStream& operator >>(DataStream& packet, LobbyTeamInfo& data)
{
	packet.extract(&data.m_teamColor, sizeof(int));
	packet >> data.m_teamName;
	size_t playerSize;
	packet >> playerSize;
	for (size_t i = 0; i < playerSize; i++)
	{
		uint64_t intId;
		packet >> intId;
		data.m_players.push_back(CSteamID(intId));
	}
	return packet;
}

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
	PlayerLoadoutInfo m_loadout;
};
inline DataStream& operator <<(DataStream& packet, const SyncMembersData& data)
{
	return packet << data.m_steamId.ConvertToUint64() << data.m_readyState << data.m_teamIndex << data.m_loadout;
}
inline DataStream& operator >>(DataStream& packet, SyncMembersData& data)
{
	uint64 steamId;
	packet >> steamId;
	data.m_steamId = CSteamID(steamId);
	return packet >> data.m_readyState >> data.m_teamIndex >> data.m_loadout;
}

struct LobbyCreationInfo
{
	std::wstring name = L"Lobby";
	std::wstring password;
	bool isPrivate = false;
	bool isCustom = true; // quickmatch(matchmaking) or custom match
	bool isLockedSettings = true;
	GameModeType gamemode = GameModeType::FFA8P;
};
inline DataStream& operator << (DataStream& packet, const LobbyCreationInfo& data)
{
	packet << data.name;
	packet << data.password;
	packet << data.isPrivate;
	packet << data.isCustom;
	packet << data.isLockedSettings;
	packet << (uint8_t)data.gamemode;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, LobbyCreationInfo& data)
{
	packet >> data.name;
	packet >> data.password;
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
			// Use locale-independent parsing to avoid comma decimal separator issues
			char* endPtr = nullptr;
			float result = std::strtof(value.c_str(), &endPtr);
			if (endPtr == value.c_str() || *endPtr != '\0') {
				// Parsing failed, return default
				return defaultValue;
			}
			return result;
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

	struct PlayerInfo {
		CSteamID m_steamId;
		std::wstring m_name;
		bool m_readyState = false;
		int m_teamIndex = -1;
		PlayerLoadoutInfo m_loadout;
		PlayerInfo(CSteamID steamID = k_steamIDNil) : m_steamId(steamID) {}
	};
	std::vector<PlayerInfo> m_lobbyMembers;
	std::vector<PlayerInfo> m_lobbyBots;
	std::vector<LobbyTeamInfo> m_lobbyTeams;

	std::vector<SyncMembersData> getSyncMemberInfo() const {
		std::vector<SyncMembersData> members;
		for (const PlayerInfo& player : m_lobbyMembers)
		{
			SyncMembersData info;
			info.m_steamId = player.m_steamId;
			info.m_teamIndex = player.m_teamIndex;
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
		for (const PlayerInfo& player : m_lobbyBots)
		{
			SyncBotsData info;
			info.m_name = player.m_name;
			info.m_teamIndex = player.m_teamIndex;
			info.m_loadout = player.m_loadout;
			bots.push_back(info);
		}
		return bots;
	}

	PlayerInfo* getMember(CSteamID steamId) const {
		auto memberIter = std::find_if(m_lobbyMembers.begin(), m_lobbyMembers.end(), [=](const PlayerInfo& player) { return player.m_steamId == steamId; });
		if (memberIter != m_lobbyMembers.end())
			return memberIter._Ptr;
		return nullptr;
	}
	PlayerInfo* getBot(std::wstring name) const {
		auto botIter = std::find_if(m_lobbyBots.begin(), m_lobbyBots.end(), [=](const PlayerInfo& player) { return player.m_name == name; });
		if (botIter != m_lobbyBots.end())
			return botIter._Ptr;
		return nullptr;
	}
	bool getLobbyMember(CSteamID steamId, LobbyPlayerInfo& lobbyMember) const {
		PlayerInfo* member = getMember(steamId);
		if (member) {
			lobbyMember.m_steamId = member->m_steamId;
			lobbyMember.m_name = member->m_name;
			lobbyMember.m_teamIndex = member->m_teamIndex;
			lobbyMember.m_playerColor = m_lobbyTeams[member->m_teamIndex].m_teamColor;
			lobbyMember.m_isBot = false;
			lobbyMember.m_loadout = member->m_loadout;
			lobbyMember.m_readyState = member->m_readyState;
			return true;
		}
		return false;
	}
	bool getLobbyBot(std::wstring name, LobbyPlayerInfo& lobbyBot) const {
		PlayerInfo* bot = getBot(name);
		if (bot) {
			lobbyBot.m_steamId = bot->m_steamId;
			lobbyBot.m_name = bot->m_name;
			lobbyBot.m_teamIndex = bot->m_teamIndex;
			lobbyBot.m_playerColor = m_lobbyTeams[bot->m_teamIndex].m_teamColor;
			lobbyBot.m_isBot = true;
			lobbyBot.m_loadout = bot->m_loadout;
			lobbyBot.m_readyState = bot->m_readyState;
			return true;
		}
		return false;
	}
	std::vector<PlayerInfo> getPlayers() const
	{
		std::vector<PlayerInfo> players;
		players.reserve(m_lobbyMembers.size() + m_lobbyBots.size());
		for (auto& player : m_lobbyMembers)
			players.push_back(player);
		for (auto& player : m_lobbyBots)
			players.push_back(player);
		return players;
	}
	std::vector<LobbyPlayerInfo> getLobbyPlayers() const
	{
		std::vector<LobbyPlayerInfo> players;
		players.reserve(m_lobbyMembers.size() + m_lobbyBots.size());
		for (auto& player : m_lobbyMembers) {
			LobbyPlayerInfo lobbyPlayer;
			if (getLobbyMember(player.m_steamId, lobbyPlayer))
				players.push_back(lobbyPlayer);
		}
		for (auto& player : m_lobbyBots) {
			LobbyPlayerInfo lobbyPlayer;
			if (getLobbyBot(player.m_name, lobbyPlayer))
				players.push_back(lobbyPlayer);
		}
		return players;
	}

	bool isLobbyFull() const {
		const size_t nrOfPlayers = m_lobbyMembers.size() + m_lobbyBots.size();
		const GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode];
		return nrOfPlayers >= gamemodeInfo.playerCapacity;
	}
	bool isTeamFull(int teamIndex) const {
		size_t nrOfPlayersInTeam = 0;
		for (const PlayerInfo& info : m_lobbyMembers)
			if (info.m_teamIndex == teamIndex)
				nrOfPlayersInTeam++;
		for (const PlayerInfo& info : m_lobbyBots)
			if (info.m_teamIndex == teamIndex)
				nrOfPlayersInTeam++;
		const GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode];
		return nrOfPlayersInTeam >= gamemodeInfo.teamCapacity;
	}
	bool validTeamIdx(int teamIndex) const {
		return teamIndex >= 0 && teamIndex < m_lobbyTeams.size();
	}

	bool removeBotsIfOverflowing() {
		const size_t nrOfPlayers = m_lobbyMembers.size() + m_lobbyBots.size();
		const GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode];
		if (nrOfPlayers >= gamemodeInfo.playerCapacity) {
			// too many players
			// remove bots
			const int nrOfBotsToRemove = (int)nrOfPlayers - (int)gamemodeInfo.playerCapacity;
			for (int i = 0; i < nrOfBotsToRemove && !m_lobbyBots.empty(); i++)
				removeBot(m_lobbyBots.back().m_name);
		}
		return nrOfPlayers != m_lobbyMembers.size() + m_lobbyBots.size();
	}

	void addMember(const PlayerInfo& player) {
		m_lobbyMembers.push_back(player);
		removeBotsIfOverflowing();
	}
	bool addMember(CSteamID steamId) {
		if (isLobbyFull())
			return false; // lobby full
		if (getMember(steamId) != nullptr)
			return false; // player already exist
		PlayerInfo playerInfo(steamId);
		playerInfo.m_readyState = false;
		playerInfo.m_teamIndex = getTeamForNewPlayer();
		playerInfo.m_name = L""; // Name will be set later
		playerInfo.m_loadout = PlayerLoadoutInfo();
		addMember(playerInfo);
		return true;
	}
	void setMembers(const std::vector<SyncMembersData>& members) {
		m_lobbyMembers.clear();
		// add all members with valid teams
		for (const SyncMembersData& memberInfo : members)
		{
			int teamIdx = memberInfo.m_teamIndex;
			const bool invalidTeamIdx = (teamIdx < 0 || teamIdx >= m_lobbyTeams.size());
			if (!invalidTeamIdx) {
				PlayerInfo player;
				player.m_steamId = memberInfo.m_steamId;
				player.m_name = L""; // will be set later
				player.m_loadout = memberInfo.m_loadout;
				player.m_readyState = memberInfo.m_readyState;
				player.m_teamIndex = memberInfo.m_teamIndex;
				addMember(player);
			}
		}
		// add all amembers with invalid teams
		for (const SyncMembersData& memberInfo : members)
		{
			int teamIdx = memberInfo.m_teamIndex;
			const bool invalidTeamIdx = (teamIdx < 0 || teamIdx >= m_lobbyTeams.size());
			if (invalidTeamIdx) {
				PlayerInfo player;
				player.m_steamId = memberInfo.m_steamId;
				player.m_name = L""; // will be set later
				player.m_loadout = memberInfo.m_loadout;
				player.m_readyState = memberInfo.m_readyState;
				player.m_teamIndex = getTeamForNewPlayer();
				addMember(player);
			}
		}
	}
	void removeMember(CSteamID steamId) {
		auto playerIter = std::find_if(m_lobbyMembers.begin(), m_lobbyMembers.end(), [=](const PlayerInfo& data) { return data.m_steamId == steamId; });
		if (playerIter != m_lobbyMembers.end())
			m_lobbyMembers.erase(playerIter);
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
			//"Daddy",
			"Fappy",
			"Faggy",
			"Fatty"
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
		size_t nrOfBots = m_lobbyBots.size();
		std::wstring retName = L"BOT" + std::to_wstring(nrOfBots); // default name if failed finding name
		static std::vector<std::string> s_botNames = createBotNameList(); // Create once
		std::vector<std::string> botNames = s_botNames; // editable copy
		while (botNames.size() > 0)
		{
			size_t randIdx = rand() % botNames.size(); // random index in list
			std::wstring name = str2wstr(botNames[randIdx]);
			auto iterBot = std::find_if(m_lobbyBots.begin(), m_lobbyBots.end(), [name](const PlayerInfo& bot) { return bot.m_name == name; });
			if (iterBot == m_lobbyBots.end()) {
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
	void addBot(const PlayerInfo& player) {
		m_lobbyBots.push_back(player);
		removeBotsIfOverflowing();
	}
	bool addBot(std::wstring name, int teamIndex, PlayerLoadoutInfo loadout = PlayerLoadoutInfo()) {
		if (!validTeamIdx(teamIndex))
			return false;
		if (getBot(name) != nullptr)
			return false; // bot already exist with name
		PlayerInfo newBot = PlayerInfo(k_steamIDNil);
		newBot.m_readyState = true;
		newBot.m_name = name;
		newBot.m_teamIndex = teamIndex;
		newBot.m_loadout = loadout;
		addBot(newBot);
		return true;
	}
	void addRandomBot() {
		const std::wstring botName = getRandomBotName();
		addBot(botName, getTeamForNewPlayer());
	}
	void removeBot(std::wstring botName) {
		auto iter = std::find_if(m_lobbyBots.begin(), m_lobbyBots.end(), [botName](const PlayerInfo& bot) { return bot.m_name == botName; });
		if (iter != m_lobbyBots.end())
			m_lobbyBots.erase(iter);
	}
	void setBots(const std::vector<SyncBotsData>& bots) {
		m_lobbyBots.clear();
		// add all bots with valid teams
		for (const SyncBotsData& botInfo : bots)
		{
			const int teamIdx = botInfo.m_teamIndex;
			const bool invalidTeamIdx = (teamIdx < 0 || teamIdx >= m_lobbyTeams.size());
			if (!invalidTeamIdx) {
				addBot(botInfo.m_name, teamIdx, botInfo.m_loadout);
			}
		}
		// add all bots with invalid teams
		for (const SyncBotsData& botInfo : bots)
		{
			const int teamIdx = botInfo.m_teamIndex;
			const bool invalidTeamIdx = (teamIdx < 0 || teamIdx >= m_lobbyTeams.size());
			if (invalidTeamIdx) {
				addBot(botInfo.m_name, getTeamForNewPlayer(), botInfo.m_loadout);
			}
		}
	}

	void reconfigureLobbyForGamemode(GameModeType gamemode) {
		// Setup new teams
		const std::vector<LobbyTeamInfo> previousTeams = m_lobbyTeams;
		std::vector<LobbyTeamInfo> newTeams;
		const GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)gamemode];
		newTeams.resize(gamemodeInfo.teamCapacity);
		std::vector<TeamVariables::ColorType> teamColors;
		for (size_t i = 0; i < TeamVariables::MAX_COLORS; i++)
			teamColors.push_back((TeamVariables::ColorType)i);
		std::vector<std::wstring> teamNames = TeamVariables::teamNames;
		for (size_t i = 0; i < newTeams.size(); i++)
		{
			if (i < m_lobbyTeams.size()) {
				// reuse old team color and name
				newTeams[i].m_teamColor = m_lobbyTeams[i].m_teamColor;
				newTeams[i].m_teamName = m_lobbyTeams[i].m_teamName;
				teamColors.erase(std::find(teamColors.begin(), teamColors.end(), m_lobbyTeams[i].m_teamColor));
				teamNames.erase(std::find(teamNames.begin(), teamNames.end(), m_lobbyTeams[i].m_teamName));
			}
			else {
				int randColIdx = rand() % teamColors.size();
				newTeams[i].m_teamColor = teamColors[randColIdx];
				teamColors.erase(teamColors.begin() + randColIdx);

				int randNameIdx = rand() % teamNames.size();
				newTeams[i].m_teamName = teamNames[randNameIdx];
				teamNames.erase(teamNames.begin() + randNameIdx);
			}
		}
		m_lobbyTeams = newTeams;
		// Fix player teams (and try to keep their colors)
		std::vector<PlayerInfo> members = m_lobbyMembers;
		std::vector<PlayerInfo> bots = m_lobbyBots;
		m_lobbyMembers.clear();
		m_lobbyBots.clear();
		for (PlayerInfo& player : members)
		{
			const TeamVariables::ColorType desiredColor = previousTeams[player.m_teamIndex].m_teamColor; // check previous team color
			player.m_teamIndex = getTeamForNewPlayer();
			const TeamVariables::ColorType newTeamColor = m_lobbyTeams[player.m_teamIndex].m_teamColor; // check new team color
			if (desiredColor != newTeamColor)
				swapColorToTeam(player.m_teamIndex, desiredColor); // try to switch color
			addMember(player);
		}
		for (PlayerInfo& player : bots) {
			player.m_teamIndex = getTeamForNewPlayer();
			addBot(player);
		}
		// fix overflowing
		removeBotsIfOverflowing();
	}
	void initLobbyTeams() {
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

	int getTeamForNewPlayer() {
		/*
		* Get team with fewest members
		*/
		const std::vector<PlayerInfo> players = getPlayers();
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
		return fewestTeam;
	}

	void setTeams(const std::vector<SyncTeamsData>& teams) {
		const std::vector<LobbyTeamInfo> previousTeams = m_lobbyTeams;
		// Set teams
		m_lobbyTeams.clear();
		for (const SyncTeamsData& team : teams)
		{
			LobbyTeamInfo teamInfo;
			teamInfo.m_teamColor = team.m_teamColor;
			teamInfo.m_teamName = team.m_teamName;
			m_lobbyTeams.push_back(teamInfo);
		}

		// Fix player teams
		std::vector<PlayerInfo> members = m_lobbyMembers;
		std::vector<PlayerInfo> bots = m_lobbyBots;
		m_lobbyMembers.clear();
		m_lobbyBots.clear();
		for (PlayerInfo& player : members)
		{
			if (!validTeamIdx(player.m_teamIndex))
				player.m_teamIndex = getTeamForNewPlayer();
			addMember(player);
		}
		for (PlayerInfo& player : bots) {
			if (!validTeamIdx(player.m_teamIndex))
				player.m_teamIndex = getTeamForNewPlayer();
			addBot(player);
		}
		m_lobbyMembers = members;
		m_lobbyBots = bots;

		// fix overflowing
		removeBotsIfOverflowing();
	}
	void setTeamName(int teamIdx, std::wstring teamName) {
		if (teamIdx >= 0 && teamIdx < m_lobbyTeams.size())
			m_lobbyTeams[teamIdx].m_teamName = teamName;
	}
	void setTeamColor(int teamIdx, TeamVariables::ColorType color) {
		if (teamIdx >= 0 && teamIdx < m_lobbyTeams.size()) {
			LobbyTeamInfo& teamInfo = m_lobbyTeams[teamIdx];
			teamInfo.m_teamColor = color;
		}
	}
	bool swapColorToTeam(int teamIdx, TeamVariables::ColorType requestedColor) {
		if (teamIdx < 0 || teamIdx >= (int)m_lobbyTeams.size())
			return false;
		LobbyTeamInfo& requestedTeam = m_lobbyTeams[teamIdx];
		auto teamIter = std::find_if(m_lobbyTeams.begin(), m_lobbyTeams.end(), [=](const LobbyTeamInfo& info) { return info.m_teamColor == requestedColor; });
		int teamIndex = (int)(teamIter - m_lobbyTeams.begin());
		const std::vector<PlayerInfo> players = getPlayers();
		auto playerIter = std::find_if(players.begin(), players.end(), [=](const PlayerInfo& info) { return info.m_teamIndex == teamIndex; });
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
	bool setTeamForMember(CSteamID steamId, int teamIndex) {
		if (!validTeamIdx(teamIndex))
			return false; // invalid team idx
		if (isTeamFull(teamIndex))
			return false;
		PlayerInfo* playerInfo = getMember(steamId);
		if (playerInfo) {
			playerInfo->m_teamIndex = teamIndex;
			return true;
		}
		return false;
	}

	bool isMembersReady() const {
		bool allReady = true;
		for (const PlayerInfo& player : m_lobbyMembers)
			allReady &= player.m_readyState;
		return allReady;
	}
	void resetReadyStates() {
		for (PlayerInfo& player : m_lobbyMembers)
			player.m_readyState = false;
	}

	bool setLobbySettings(const LobbySettings& settings, bool& gamemodeChanged) {
		GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)settings.gamemode];
		size_t numberOfMembers = m_lobbyMembers.size(); // only check real players (will remove bots if overflowing)
		bool validSettings = (settings.gamemode != GameModeType::None && numberOfMembers <= gamemodeInfo.playerCapacity);
		if (validSettings) {
			gamemodeChanged = (settings.gamemode != m_lobbySettings.gamemode);
			m_lobbySettings = settings;
			if (gamemodeChanged) {
				reconfigureLobbyForGamemode(settings.gamemode);
			}
		}
		else {
			gamemodeChanged = false;
		}
		return validSettings;
	}

	void clear() {
		m_lobbySettings = LobbySettings();
		m_lobbyMembers.clear();
		m_lobbyBots.clear();
		m_lobbyTeams.clear();
	}
};