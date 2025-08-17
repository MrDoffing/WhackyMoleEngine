#include "pch.h"
#include "Lobby_Online.h"
#include "GameplayEvents.h"
#include "Network.h"
#include "UIEvents.h"
#include "Localization.h"

void Lobby_Online::OnLobbyCreated(LobbyCreated_t* pCallback, bool bIOFailure)
{
	if (bIOFailure) {
		LOG_ERROR("Failed creating lobby. IO Failure!");
		m_lobbyStatus = LobbyStatus::Broken;
		return;
	}
	const CLobbyID lobbyId = CSteamID(pCallback->m_ulSteamIDLobby);
	switch (pCallback->m_eResult)
	{
	case EResult::k_EResultOK: {
		m_lobbyStatus = LobbyStatus::Partial;
		m_lobbyId = lobbyId;
		LOG_MESSAGE("Lobby created. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby));
		SteamMatchmaking()->SetLobbyGameServer(lobbyId, INADDR_ANY, SERVER_PORT, lobbyId);
		SteamMatchmaking()->SetLobbyData(lobbyId, "lobbyType", std::to_string((int)LobbyType::Match).c_str()); // int
		SteamMatchmaking()->SetLobbyData(lobbyId, "name", wstr2str(m_activeLobbyCreationInfo.name).c_str()); // string
		SteamMatchmaking()->SetLobbyData(lobbyId, "inMatch", std::to_string(false).c_str()); // bool
		SteamMatchmaking()->SetLobbyData(lobbyId, "gamemode", std::to_string((int)m_activeLobbyCreationInfo.gamemode).c_str()); // int
		SteamMatchmaking()->SetLobbyData(lobbyId, "isCustom", std::to_string((int)m_activeLobbyCreationInfo.isCustom).c_str()); // bool
		SteamMatchmaking()->SetLobbyData(lobbyId, "isLockedSettings", std::to_string((int)m_activeLobbyCreationInfo.isLockedSettings).c_str()); // bool
	} break;
	case EResult::k_EResultNoConnection:
		LOG_WARNING("Failed creating lobby. Returned with failure (No Connection)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultTimeout:
		LOG_WARNING("Failed creating lobby. Returned with failure (Timeout)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultFail:
		LOG_WARNING("Failed creating lobby. Returned with failure (Fail)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultAccessDenied:
		LOG_WARNING("Failed creating lobby. Returned with failure (Denied)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultLimitExceeded:
		LOG_WARNING("Failed creating lobby. Returned with failure (Limit Exceeded)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	default:
		LOG_WARNING("Failed creating lobby. Unhandled result!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	}
}

void Lobby_Online::OnLobbyEnter(LobbyEnter_t* pCallback)
{
	switch (pCallback->m_EChatRoomEnterResponse)
	{
	case k_EChatRoomEnterResponseSuccess: {
		m_lobbyStatus = LobbyStatus::Healthy;
		m_lobbyId = pCallback->m_ulSteamIDLobby;

		LOG_MESSAGE("Entered Lobby. LobbyId: " + std::to_string(m_lobbyId.ConvertToUint64()));

		// Fetch lobby properties
		DataDictionary lobbyDataDict = ExtractLobbyData(m_lobbyId);
		m_lobbyName = lobbyDataDict.getValueFromKey("name");
		m_lobbySettings.gamemode = (GameModeType)lobbyDataDict.getValueFromKey_asInt("gamemode"); // GameModeType
		m_isCustom = lobbyDataDict.getValueFromKey_asBool("isCustom");
		m_isLockedSettings = lobbyDataDict.getValueFromKey_asBool("isLockedSettings");
		m_lobbySettings.seed = rand();

		setupLobbyTeams();
		updateLobbyMembers();

		break;
	}
	case k_EChatRoomEnterResponseError:
		LOG_WARNING("Failed entering lobby! (ResponseError)");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	default:
		LOG_ERROR("Failed entering lobby. LobbyEnter_t callback returned invalid enter response!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	}
}

void Lobby_Online::OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback)
{
	LOG_MESSAGE("LobbyDataUpdate: " + std::to_string(pCallback->m_ulSteamIDLobby));
	if (pCallback->m_bSuccess) {
		if (pCallback->m_ulSteamIDMember == pCallback->m_ulSteamIDLobby) {
			// lobby received update
			LOG_MESSAGE(" - Lobby Data Updated");
		}
		else {
			// member received update
			LOG_MESSAGE(" - Member Updated: " + std::to_string(pCallback->m_ulSteamIDMember));
			CSteamID memberId = pCallback->m_ulSteamIDMember;

		}
	}
	else {
		LOG_WARNING(" - Update failed!");
	}
}

void Lobby_Online::OnPersonaStateChange(PersonaStateChange_t* pCallback)
{
	CSteamID steamId(pCallback->m_ulSteamID);
	int flags = pCallback->m_nChangeFlags;
	if (flags & EPersonaChange::k_EPersonaChangeName) {
		LobbyPlayerInfo* player = getLobbyPlayer(steamId);
		if (player) {
			std::string personaName = SteamFriends()->GetFriendPersonaName(steamId);
			player->m_name = str2wstr(personaName);
		}
	}
}

void Lobby_Online::OnLobbyChatMsg(LobbyChatMsg_t* pCallback)
{
	const size_t dataSize = 4 * 1024; // 4kb
	BYTE data[dataSize];
	CSteamID steamIdSender;
	EChatEntryType type;
	int actualDataSize = SteamMatchmaking()->GetLobbyChatEntry(pCallback->m_ulSteamIDLobby, pCallback->m_iChatID, &steamIdSender, data, dataSize, &type);
	if (type == EChatEntryType::k_EChatEntryTypeChatMsg) {
		DataStream message;
		message.append(data, actualDataSize);
		handleChatMessage(steamIdSender, message);
	}
	else {
		LOG_MESSAGE("Unhandled ChatEntryType " + std::to_string(type));
	}
}

void Lobby_Online::OnLobbyChatUpdate(LobbyChatUpdate_t* pCallback)
{
	LOG_MESSAGE("OnLobbyChatUpdate:" + std::to_string(pCallback->m_ulSteamIDLobby));
	LOG_MESSAGE(" - Owner:" + std::to_string(SteamMatchmaking()->GetLobbyOwner(pCallback->m_ulSteamIDLobby).ConvertToUint64()));
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeEntered) {
		// player entered lobby
		CSteamID steamIdNewMember = pCallback->m_ulSteamIDUserChanged;
		LOG_MESSAGE(" - Player entered lobby: " + std::to_string(steamIdNewMember.ConvertToUint64()));
		//LobbyPlayerInfo newPlayer(steamIdNewMember);
		//bool waitForCallback = SteamFriends()->RequestUserInformation(steamIdNewMember, true); // might create callback (PersonaStateChange)
		//if (!waitForCallback) {
		//	std::string personaName = SteamFriends()->GetFriendPersonaName(steamIdNewMember);
		//	newPlayer.m_name = str2wstr(personaName);
		//	LOG_MESSAGE("Received Persona Name (" + personaName + ") for steamId: " + std::to_string(steamIdNewMember.ConvertToUint64()));
		//}
		//m_lobbyPlayers.push_back(newPlayer);
		//if (isLobbyOwner()) {
		//	getTeamForNewPlayer(newPlayer.m_teamIndex, newPlayer.m_playerColor);
		//	message_setTeam(newPlayer.m_steamId, newPlayer.m_teamIndex);
		//	message_setReadyState(newPlayer.m_steamId, newPlayer.m_readyState);
		//	syncLobbyMemberInfo();
		//}
	}
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeLeft) {
		CSteamID steamIdLeftMember = pCallback->m_ulSteamIDUserChanged;
		LOG_MESSAGE(" - Player left lobby: " + std::to_string(steamIdLeftMember.ConvertToUint64()));
		//for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
		//{
		//	if (m_lobbyPlayers[i].m_steamId == steamIdLeftMember) {
		//		m_lobbyPlayers.erase(m_lobbyPlayers.begin() + i);
		//		break;
		//	}
		//}
	}
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeDisconnected) {
		CSteamID steamIdDisconnectedMember = pCallback->m_ulSteamIDUserChanged;
		LOG_MESSAGE(" - Player disconnected from lobby: " + std::to_string(steamIdDisconnectedMember.ConvertToUint64()));
		//for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
		//{
		//	if (m_lobbyPlayers[i].m_steamId == steamIdDisconnectedMember) {
		//		m_lobbyPlayers.erase(m_lobbyPlayers.begin() + i);
		//		break;
		//	}
		//}
	}
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeKicked) {
		CSteamID steamIdKickedMember = pCallback->m_ulSteamIDUserChanged;
		LOG_MESSAGE(" - Player kicked from lobby: " + std::to_string(steamIdKickedMember.ConvertToUint64()));
		//for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
		//{
		//	if (m_lobbyPlayers[i].m_steamId == steamIdKickedMember) {
		//		m_lobbyPlayers.erase(m_lobbyPlayers.begin() + i);
		//		break;
		//	}
		//}
	}
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeBanned) {
		CSteamID steamIdBannedMember = pCallback->m_ulSteamIDUserChanged;
		LOG_MESSAGE(" - Player banned from lobby: " + std::to_string(steamIdBannedMember.ConvertToUint64()));
		//for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
		//{
		//	if (m_lobbyPlayers[i].m_steamId == steamIdBannedMember) {
		//		m_lobbyPlayers.erase(m_lobbyPlayers.begin() + i);
		//		break;
		//	}
		//}
	}
}

LobbyPlayerInfo* Lobby_Online::getLobbyPlayer(CSteamID steamId)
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

std::vector<LobbyTeamInfo> Lobby_Online::getLobbyTeams() const
{
	return m_lobbyTeams;
}

CSteamID Lobby_Online::getLobbyOwner() const
{
	return SteamMatchmaking()->GetLobbyOwner(m_lobbyId);
}

bool Lobby_Online::isLobbyOwner() const
{
	return SteamMatchmaking()->GetLobbyOwner(m_lobbyId) == SteamUser()->GetSteamID();
}

void Lobby_Online::setupLobbyTeams()
{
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

void Lobby_Online::updateLobbyMembers()
{
	std::vector<bool> updatedPlayers;
	updatedPlayers.resize(m_lobbyPlayers.size());

	// fetch lobby members info
	bool addedNewPlayer = false;
	int memberCount = SteamMatchmaking()->GetNumLobbyMembers(m_lobbyId);
	for (int iMember = 0; iMember < memberCount; iMember++)
	{
		CSteamID memberId = SteamMatchmaking()->GetLobbyMemberByIndex(m_lobbyId, iMember);
		int lobbyPlayerIndex = -1;
		for (size_t iPlayer = 0; iPlayer < m_lobbyPlayers.size(); iPlayer++)
		{
			if (m_lobbyPlayers[iPlayer].m_steamId == memberId)
			{
				lobbyPlayerIndex = (int)iPlayer;
				break;
			}
		}

		if (lobbyPlayerIndex == -1) {
			// create player
			LobbyPlayerInfo newPlayer(memberId);
			// update name
			bool waitForCallback = SteamFriends()->RequestUserInformation(memberId, true); // might create callback (PersonaStateChange)
			if (!waitForCallback) {
				std::string personaName = SteamFriends()->GetFriendPersonaName(memberId);
				newPlayer.m_name = str2wstr(personaName);
				LOG_MESSAGE("Received Persona Name (" + personaName + ") for steamId: " + std::to_string(memberId.ConvertToUint64()));
			}
			// update team
			if (isLobbyOwner()) {
				// determine team for player
				getTeamForNewPlayer(newPlayer.m_teamIndex, newPlayer.m_playerColor);
			}

			// add player to list
			m_lobbyPlayers.push_back(newPlayer);
			updatedPlayers.push_back(true); // updated new player
			addedNewPlayer = true;
		}
		else {
			// already exist, preserve player
			updatedPlayers[lobbyPlayerIndex] = true;
		}
	}
	// remove old players
	bool removedPlayer = false;
	for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
	{
		if (!updatedPlayers[i]) {
			removedPlayer = true;
			m_lobbyPlayers.erase(m_lobbyPlayers.begin() + i);
			i--;
		}
	}
	// sync
	if (isLobbyOwner()) {
		if (addedNewPlayer) { // sync to new player
			{ // remove bot if too many players
				const std::vector<LobbyPlayerInfo> players = getLobbyPlayers();
				int nrOfExceedingPlayers = (int)players.size() - GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode].playerCapacity;
				if (nrOfExceedingPlayers > 0) {
					if (m_botPlayers.size() > 0) {
						for (size_t i = 0; i < nrOfExceedingPlayers; i++)
						{
							if (!m_botPlayers.empty())
								m_botPlayers.pop_back();
							else
								break;
						}
						message_syncBots();
						fixPlayerTeams();
					}
				}
			}

			message_syncLobbySettings(m_lobbySettings);
			message_syncBots();
			message_syncTeamInfo();
		}
		if (addedNewPlayer || removedPlayer) {
			syncLobbyMemberInfo();
			fixPlayerTeams();
		}
	}
}

void Lobby_Online::syncLobbyMemberInfo()
{
	for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
	{
		const LobbyPlayerInfo& player = m_lobbyPlayers[i];
		// team index
		message_setTeam(player.m_steamId, player.m_teamIndex);
		message_setReadyState(player.m_steamId, player.m_readyState);
	}
}

std::vector<std::string> Lobby_Online::createBotNameList()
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
		//"Fappy",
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

std::wstring Lobby_Online::getRandomBotName() const
{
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

void Lobby_Online::addBot(std::wstring name, int teamIndex, TeamVariables::ColorType teamColor)
{
	LobbyPlayerInfo newBot = LobbyPlayerInfo(k_steamIDNil);
	newBot.m_readyState = true;
	newBot.m_isBot = true;
	newBot.m_name = name;
	newBot.m_teamIndex = teamIndex;
	newBot.m_playerColor = teamColor;

	m_botPlayers.push_back(newBot);
}

void Lobby_Online::fixPlayerTeams()
{
	// reset player teams
	for (auto& player : m_lobbyPlayers)
		player.m_teamIndex = -1;
	for (auto& player : m_botPlayers)
		player.m_teamIndex = -1;

	// set player teams
	for (auto& player : m_lobbyPlayers)
	{
		getTeamForNewPlayer(player.m_teamIndex, player.m_playerColor);
		message_setTeam(player.m_steamId, player.m_teamIndex);
	}
	// reset bots (client will remove and readd all bots)
	message_clearBots();
	for (auto& player : m_botPlayers)
	{
		getTeamForNewPlayer(player.m_teamIndex, player.m_playerColor);
		message_addBot(player.m_name, player.m_teamIndex, player.m_playerColor);
	}
	message_syncTeamInfo();
}

void Lobby_Online::getTeamForNewPlayer(int& team, TeamVariables::ColorType& color) const
{
	/*
	* Get team with fewest members
	*/
	GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode];
	const std::vector<LobbyPlayerInfo> players = getLobbyPlayers();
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

void Lobby_Online::handleChatMessage(CSteamID steamIdSender, DataStream& message)
{
	int tempType;
	message >> tempType;
	ChatMessageType messageType = (ChatMessageType)tempType;
	LobbyPlayerInfo* sender = getLobbyPlayer(steamIdSender);
	bool validSender = sender != nullptr;
	bool isSender = (getSteamId() == steamIdSender);
	switch (messageType)
	{
	case Lobby_Online::SetPlayerTeam: {
		int teamIndex;
		uint64 steamId;
		message >> steamId >> teamIndex;
		LobbyPlayerInfo* player = getLobbyPlayer(steamId);
		if (player) {
			// remove from previous team
			if (player->m_teamIndex != -1) {
				std::vector<CSteamID>& players = m_lobbyTeams[player->m_teamIndex].m_players;
				auto playerIter = std::find_if(players.begin(), players.end(), [=](const CSteamID& id) { return id == steamId; });
				if (playerIter != players.end())
					players.erase(playerIter);
			}
			// set player
			player->m_teamIndex = teamIndex;
			player->m_playerColor = m_lobbyTeams[teamIndex].m_teamColor;
			// append to team
			m_lobbyTeams[teamIndex].m_players.push_back(steamId);
		}
		break;
	}
	case Lobby_Online::RequestPlayerTeam: {
		if (isLobbyOwner() && validSender) {
			int teamIndex;
			message >> teamIndex;
			message_setTeam(steamIdSender, teamIndex);
		}
		break;
	}
	case Lobby_Online::RequestTimeLimit: {
		size_t duration = 0;
		message >> duration;
		m_enableTimeLimit = true;
		m_countdownTimer = duration;
		break;
	}
	case Lobby_Online::RequestPlayerColor: {
		bool isTeams = m_lobbySettings.isTeams(); // may only request colors if free for all
		if (isLobbyOwner() && validSender && !isTeams) {
			int color; // TeamVariables::ColorType
			message >> color;
			// check if unreserved
			LobbyTeamInfo& senderTeam = m_lobbyTeams[sender->m_teamIndex];
			auto teamIter = std::find_if(m_lobbyTeams.begin(), m_lobbyTeams.end(), [=](const LobbyTeamInfo& info) { return info.m_teamColor == (TeamVariables::ColorType)color; });
			int teamIndex = (int)(teamIter - m_lobbyTeams.begin());
			const std::vector<LobbyPlayerInfo> players = getLobbyPlayers();
			auto playerIter = std::find_if(players.begin(), players.end(), [=](const LobbyPlayerInfo& info) { return info.m_teamIndex == teamIndex; });
			if (playerIter == players.end()) {
				if (teamIter != m_lobbyTeams.end()) {
					// switch color
					teamIter->m_teamColor = senderTeam.m_teamColor;
				}
				senderTeam.m_teamColor = (TeamVariables::ColorType)color;
				message_syncTeamInfo();
			}
		}
		break;
	}
	case Lobby_Online::RequestBot: {
		if (isLobbyOwner()) {
			bool isNotFull = getLobbyPlayers().size() < GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode].playerCapacity;
			if (isNotFull) {
				std::wstring name = getRandomBotName();
				int teamIdx;
				TeamVariables::ColorType teamCol;
				getTeamForNewPlayer(teamIdx, teamCol);

				addBot(name, teamIdx, teamCol);
				message_addBot(name, teamIdx, teamCol);
			}
		}
		break;
	}
	case Lobby_Online::RequestSettings: {
		if (isLobbyOwner()) {
			LobbySettings lobbySettings;
			message >> lobbySettings;
			setLobbySettings(lobbySettings);
		}
		break;
	}
	case Lobby_Online::RequestKickPlayer: {
		const bool isSenderLobbyOwner = (sender->m_steamId == SteamMatchmaking()->GetLobbyOwner(m_lobbyId));
		if (isSenderLobbyOwner) {
			UINT64 uint64_steamId;
			message >> uint64_steamId;
			CSteamID steamId(uint64_steamId);
			const bool isKickedPlayer = (getSteamId() == steamId);
			if (isKickedPlayer) {
				this->leaveLobby(); // leave lobby if kicked
				NotificationEvent ev;
				ev.type = NotificationEvent::Info;
				ev.title = Localization::getWString(L"ui.notifications.title_kicked");
				ev.message = Localization::getWString(L"ui.notifications.msg_kicked");
				ev.dispatch();
			}
		}
		break;
	}
	case Lobby_Online::RequestKickBot: {
		if (isLobbyOwner()) {
			std::wstring botName;
			message >> botName;
			auto iter = std::find_if(m_botPlayers.begin(), m_botPlayers.end(), [=](const LobbyPlayerInfo& bot) { return bot.m_isBot && bot.m_name == botName; });
			if (iter != m_botPlayers.end()) {
				m_botPlayers.erase(iter);
				fixPlayerTeams(); // will fix teams and sync bots
			}
		}
		break;
	}
	case Lobby_Online::AddBot: {
		if (!isSender) {
			std::wstring name;
			int teamIndex;
			int teamColor; // TeamVariables::ColorType
			message >> name >> teamIndex >> teamColor;

			addBot(name, teamIndex, (TeamVariables::ColorType)teamColor);
		}
		break;
	}
	case Lobby_Online::ClearBots: {
		if (!isSender) {
			m_botPlayers.clear();
		}
		break;
	}
	case Lobby_Online::SyncBots: {
		if (!isLobbyOwner()) {
			std::vector<LobbyBotInfo> bots;
			message >> bots;
			m_botPlayers.clear();
			for (auto bot : bots)
				addBot(bot.m_name, bot.m_teamIndex, bot.m_botColor);
		}
		break;
	}
	case Lobby_Online::SyncTeamInfo: {
		if (!isLobbyOwner()) {
			std::vector<int> teamColors; // std::vector<TeamVariables::ColorType>
			std::vector<std::wstring> teamNames;
			message >> teamColors >> teamNames;
			if (teamColors.size() == teamNames.size()) {
				m_lobbyTeams.clear();
				m_lobbyTeams.resize(teamColors.size());
				for (size_t i = 0; i < m_lobbyTeams.size(); i++) {
					m_lobbyTeams[i].m_teamColor = (TeamVariables::ColorType)teamColors[i];
					m_lobbyTeams[i].m_teamName = teamNames[i];
				}
			}
			// update colors and fill team players
			for (auto& player : m_lobbyPlayers) {
				if (player.m_teamIndex >= 0 && player.m_teamIndex < m_lobbyTeams.size()) {
					m_lobbyTeams[player.m_teamIndex].m_players.push_back(player.m_steamId);
					player.m_playerColor = m_lobbyTeams[player.m_teamIndex].m_teamColor;
				}
			}
			for (auto& player : m_botPlayers) {
				if (player.m_teamIndex >= 0 && player.m_teamIndex < m_lobbyTeams.size()) {
					player.m_playerColor = m_lobbyTeams[player.m_teamIndex].m_teamColor;
				}
			}
		}
		else {
			// update colors
			for (auto& player : m_lobbyPlayers) {
				if (player.m_teamIndex >= 0 && player.m_teamIndex < m_lobbyTeams.size()) {
					player.m_playerColor = m_lobbyTeams[player.m_teamIndex].m_teamColor;
				}
			}
			for (auto& player : m_botPlayers) {
				if (player.m_teamIndex >= 0 && player.m_teamIndex < m_lobbyTeams.size()) {
					player.m_playerColor = m_lobbyTeams[player.m_teamIndex].m_teamColor;
				}
			}
		}

		break;
	}
	case Lobby_Online::SetReadyState: {
		bool readyState;
		uint64 steamId;
		message >> steamId >> readyState;
		LobbyPlayerInfo* player = getLobbyPlayer(steamId);
		if (player) {
			player->m_readyState = readyState;
		}
		break;
	}
	case Lobby_Online::RequestReadyState: {
		if (isLobbyOwner() && validSender) {
			bool readyState;
			message >> readyState;
			bool mayChangeState = true;
			if (m_lobbyState == LobbyState::Countdown && m_enableTimeLimit) // lock ready state if countdown is active and lobby has time limit
				mayChangeState = false;
			if (mayChangeState)
				message_setReadyState(steamIdSender, readyState);
		}
		break;
	}
	case Lobby_Online::SyncLobbySettings: {
		if (!isSender) {
			message >> m_lobbySettings;
		}
		break;
	}
	case Lobby_Online::StartCountdown: {
		m_lobbyState = LobbyState::Countdown;
		m_countdownTimer = m_countdownTimerDuration; // reset timer
		m_sentMessage_startCountdown = false; // reset send message switch

		LobbyCountdownStartedEvent event;
		event.dispatch();
		break;
	}
	case Lobby_Online::AbortCountdown:
		m_lobbyState = LobbyState::Setup;
		break;
	case Lobby_Online::Connect: {
		if (m_lobbyState != LobbyState::Connecting) {
			m_lobbyState = LobbyState::Connecting;
			m_countdownTimer = m_countdownTimerDuration; // reset timer
			if (isLobbyOwner()) {
				SteamMatchmaking()->SetLobbyJoinable(m_lobbyId, false);
			}
			Network::getInstance()->networkInitiate();

			// reset send message switch
			m_sentMessage_connect = false;
		}
		break;
	}
	case Lobby_Online::StartGame: {
		if (m_lobbyState != LobbyState::InGame) {
			m_lobbyState = LobbyState::InGame;
			if (isLobbyOwner()) {
				SteamMatchmaking()->SetLobbyData(m_lobbyId, "inMatch", std::to_string(true).c_str()); // bool
			}
			StartGameEvent event;
			event.dispatch();

			// reset send message switch
			m_sentMessage_startGame = false;
		}
		break;
	}
	case Lobby_Online::Reset: {
		// Reset ready sets
		for (LobbyPlayerInfo& player : m_lobbyPlayers)
		{
			player.m_readyState = false;
		}
		// Reset game state
		m_lobbyState = LobbyState::Setup;

		// Update seed for next match
		m_lobbySettings.seed = rand();

		m_enableTimeLimit = false; // disable time limit (might cause issues if kept true)

		if (isLobbyOwner()) {
			SteamMatchmaking()->SetLobbyData(m_lobbyId, "inMatch", std::to_string(false).c_str()); // bool
			message_syncLobbySettings(m_lobbySettings);
			// Note: Custom lobbies will return to lobby when match is over but quickplay/matchmaking will not return.
			//		 Player's matchmaking shall not accidently join an ended game.
			if (m_isCustom)
				SteamMatchmaking()->SetLobbyJoinable(m_lobbyId, true);
		}

		break;
	}
	default:
		LOG_MESSAGE("Unhandled message type: " + std::to_string(tempType));
		break;
	}
}

void Lobby_Online::message_setTeam(CSteamID steamIdTarget, int teamIndex)
{
	DataStream msg;
	msg << ChatMessageType::SetPlayerTeam << steamIdTarget.ConvertToUint64() << teamIndex;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::message_setReadyState(CSteamID steamIdTarget, bool readyState)
{
	DataStream msg;
	msg << ChatMessageType::SetReadyState << steamIdTarget.ConvertToUint64() << readyState;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::message_addBot(std::wstring name, int teamIndex, TeamVariables::ColorType teamColor)
{
	// sync new bot
	DataStream msg;
	msg << ChatMessageType::AddBot;
	msg << name << teamIndex << (int)teamColor;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::message_clearBots()
{
	DataStream msg;
	msg << ChatMessageType::ClearBots;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::message_syncBots()
{
	DataStream msg;
	msg << ChatMessageType::SyncBots;
	std::vector<LobbyBotInfo> bots;
	for (auto info : m_botPlayers)
		bots.push_back(LobbyBotInfo{ info.m_name, info.m_teamIndex, info.m_playerColor });
	msg << bots;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::message_syncTeamInfo()
{
	DataStream msg;
	msg << ChatMessageType::SyncTeamInfo;
	std::vector<int> teamColors;
	std::vector<std::wstring> teamNames;
	for (auto teamInfo : m_lobbyTeams) {
		teamColors.push_back((int)teamInfo.m_teamColor);
		teamNames.push_back(teamInfo.m_teamName);
	}
	msg << teamColors << teamNames;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::message_syncLobbySettings(const LobbySettings& settings)
{
	DataStream msg;
	msg << ChatMessageType::SyncLobbySettings << settings;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::requestBot()
{
	DataStream msg;
	msg << ChatMessageType::RequestBot;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::requestSettings(const LobbySettings& settings)
{
	DataStream msg;
	msg << ChatMessageType::RequestSettings;
	msg << settings;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::requestKickPlayer(CSteamID steamId)
{
	DataStream msg;
	msg << ChatMessageType::RequestKickPlayer;
	msg << steamId.ConvertToUint64();
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::requestKickBot(std::wstring botName)
{
	DataStream msg;
	msg << ChatMessageType::RequestKickBot;
	msg << botName;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

Lobby_Online::Lobby_Online()
{
	EventListener::attach<GameCompletedEvent>();
}

void Lobby_Online::message_startCountdown()
{
	if (!m_sentMessage_startCountdown) {
		m_sentMessage_startCountdown = true;
		SteamMatchmaking()->SetLobbyJoinable(m_lobbyId, false);

		DataStream msg;
		msg << ChatMessageType::StartCountdown;
		SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
	}
}

void Lobby_Online::message_abortCountdown()
{
	SteamMatchmaking()->SetLobbyJoinable(m_lobbyId, true);

	DataStream msg;
	msg << ChatMessageType::AbortCountdown;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::message_connect()
{
	if (!m_sentMessage_connect) {
		m_sentMessage_connect = true;
		DataStream msg;
		msg << ChatMessageType::Connect;
		SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
	}
}

void Lobby_Online::message_startGame()
{
	if (!m_sentMessage_startGame) {
		m_sentMessage_startGame = true;
		SteamMatchmaking()->SetLobbyJoinable(m_lobbyId, false);

		DataStream msg;
		msg << ChatMessageType::StartGame;
		SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
	}
}

void Lobby_Online::message_reset()
{
	DataStream msg;
	msg << ChatMessageType::Reset;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::onEvent(const Event* e)
{
	if (!isInLobby())
		return; // only handle event if lobby is active.

	EventID id = e->getID();
	if (GameCompletedEvent::getEventID() == id)
	{
		if (isLobbyOwner()) {
			message_reset();
		}
	}
}

void Lobby_Online::clear()
{
	I_Lobby::clear();
	m_activeLobbyCreationInfo = LobbyCreationInfo();
	m_lobbyPlayers.clear();
	m_botPlayers.clear();
	m_lobbyTeams.clear();
	m_lobbySettings = LobbySettings();
	m_sentMessage_startGame = false;
	m_lobbyState = LobbyState::Setup;
	m_countdownTimer = m_countdownTimerDuration;
	m_enableTimeLimit = false;
}

std::string Lobby_Online::getLobbyName() const
{
	return m_lobbyName;
}

LobbyState Lobby_Online::getLobbyState() const
{
	return m_lobbyState;
}

const LobbySettings& Lobby_Online::getLobbySettings() const
{
	return m_lobbySettings;
}

bool Lobby_Online::isSettingsLocked() const
{
	return m_isLockedSettings;
}

bool Lobby_Online::isCountdownActive() const
{
	if (m_lobbyState == LobbyState::Setup && m_enableTimeLimit)
		return true;
	else if (m_lobbyState == LobbyState::Countdown)
		return true;
	else
		return false;
}

size_t Lobby_Online::getCountdown() const
{
	return (size_t)ceil(max(m_countdownTimer, 0.f));
}

void Lobby_Online::setLobbySettings(const LobbySettings& settings)
{
	if (!m_isLockedSettings) {
		GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)settings.gamemode];
		size_t numberOfPlayers = getLobbyPlayers().size();
		bool validSettings = (settings.gamemode != GameModeType::None && numberOfPlayers <= gamemodeInfo.playerCapacity);
		if (validSettings) {
			bool gamemodeSwitched = (settings.gamemode != m_lobbySettings.gamemode);
			m_lobbySettings = settings;
			message_syncLobbySettings(settings);
			if (gamemodeSwitched) {
				setupLobbyTeams();
				message_syncTeamInfo(); // sync to all others which team colors
				// fix player teams
				fixPlayerTeams();
			}
		}
	}
}

std::vector<LobbyPlayerInfo> Lobby_Online::getLobbyPlayers() const
{
	std::vector<LobbyPlayerInfo> players;
	players.reserve(m_lobbyPlayers.size() + m_botPlayers.size());
	for (auto& player : m_lobbyPlayers)
		players.push_back(player);
	for (auto& player : m_botPlayers)
		players.push_back(player);
	return players;
}

void Lobby_Online::createLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	m_activeLobbyCreationInfo = lobbyCreationInfo;
	ELobbyType lobbyType = (lobbyCreationInfo.isPrivate ? ELobbyType::k_ELobbyTypePrivate : ELobbyType::k_ELobbyTypePublic);
	GameModeInfo gamemodeInfo = GAME_MODE_INFO[(size_t)lobbyCreationInfo.gamemode];
	SteamAPICall_t call = SteamMatchmaking()->CreateLobby(lobbyType, (int)gamemodeInfo.playerCapacity);
	I_LobbyCallback::connectCallback_LobbyCreated(call);
}

void Lobby_Online::joinLobby(CLobbyID lobbyId)
{
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		SteamMatchmaking()->JoinLobby(lobbyId);
		LOG_MESSAGE("Joining lobby: " + std::to_string(lobbyId.ConvertToUint64()));
	}
	else {
		LOG_MESSAGE("Failed joining lobby. Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void Lobby_Online::leaveLobby()
{
	CLobbyID lobbyId = m_lobbyId;
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		LOG_MESSAGE("Leaving lobby: " + std::to_string(lobbyId.ConvertToUint64()));
		SteamMatchmaking()->LeaveLobby(lobbyId);
		Lobby_Online::clear();
	}
	else {
		LOG_MESSAGE("Failed leaving lobby: Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void Lobby_Online::update(double dt)
{
	if (isInLobby() && getStatus() == LobbyStatus::Healthy) {
		updateLobbyMembers();

		if (isLobbyOwner()) {
			if (m_lobbyState == LobbyState::Setup) {
				// handle countdown start
				bool allPlayersReady = true;
				for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
				{
					if (!m_lobbyPlayers[i].m_readyState)
						allPlayersReady = false;
				}
				if (allPlayersReady) {
					message_startCountdown();
				}
				if (m_enableTimeLimit) {
					m_countdownTimer = max(m_countdownTimer - (float)dt, 0.f);
					if (m_countdownTimer < m_countdownTimerDuration) {
						message_startCountdown();
					}
				}
			}
			else if (m_lobbyState == LobbyState::Countdown) {
				// update countdown
				float preCountdown = m_countdownTimer;
				m_countdownTimer = max(m_countdownTimer - (float)dt, 0.f);
				if (m_countdownTimer == 0.f && preCountdown > 0) {
					message_connect();
				}
				else {
					// Note: Aborting is disabled when time limit is enabled
					//		 Unsure how to handle this behaviour.
					if (!m_enableTimeLimit) {
						// handle countdown abort
						bool allPlayersReady = true;
						for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
						{
							if (!m_lobbyPlayers[i].m_readyState)
								allPlayersReady = false;
						}
						if (!allPlayersReady) {
							message_abortCountdown();
						}
					}
				}
			}
			else if (m_lobbyState == LobbyState::Connecting) {
				// Handle start game (wait until all players have connected)
				GameServer* gameServer = Network::getInstance()->getGameServer();
				if (gameServer) {
					size_t connectedClients = gameServer->getClients().size();
					size_t lobbyPlayerCount = getLobbyPlayers().size();
					if (connectedClients == lobbyPlayerCount) {
						message_startGame();
					}
				}
			}
		}
		else { // non lobby owner logic
			if (m_lobbyState == LobbyState::Setup && m_enableTimeLimit) {
				m_countdownTimer = max(m_countdownTimer - (float)dt, 0.f);
			}
			else if (m_lobbyState == LobbyState::Countdown) {
				m_countdownTimer = max(m_countdownTimer - (float)dt, 0.f);
			}
		}
	}
}

void Lobby_Online::requestTimeLimit(size_t duration)
{
	if (isLobbyOwner()) {
		DataStream msg;
		msg << ChatMessageType::RequestTimeLimit << duration;
		SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
	}
}

void Lobby_Online::requestTeam(int teamIndex)
{
	DataStream msg;
	msg << ChatMessageType::RequestPlayerTeam << teamIndex;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::requestColor(TeamVariables::ColorType color)
{
	DataStream msg;
	msg << ChatMessageType::RequestPlayerColor << (int)color;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::requestReadyState(bool readyState)
{
	DataStream msg;
	msg << ChatMessageType::RequestReadyState << readyState;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}
