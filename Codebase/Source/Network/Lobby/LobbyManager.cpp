#include "pch.h"
#include "LobbyManager.h"
#include "GameplayEvents.h"
#include "Network.h"
#include "UIEvents.h"

void LobbyManager::OnLobbyCreated(LobbyCreated_t* pCallback)
{
	CLobbyID lobbyId = CSteamID(pCallback->m_ulSteamIDLobby);
	switch (pCallback->m_eResult)
	{
	case EResult::k_EResultOK:
		LOG_MESSAGE("Lobby created. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby));
		//m_gameServer = std::make_unique<GameServer>();
		SteamMatchmaking()->SetLobbyGameServer(lobbyId, INADDR_ANY, SERVER_PORT, lobbyId);
		SteamMatchmaking()->SetLobbyData(lobbyId, "name", wstr2str(m_activeLobbyCreationInfo.name).c_str()); // string
		SteamMatchmaking()->SetLobbyData(lobbyId, "inMatch", std::to_string(false).c_str()); // bool
		SteamMatchmaking()->SetLobbyData(lobbyId, "gamemode", std::to_string((int)m_activeLobbyCreationInfo.gamemode).c_str()); // int
		SteamMatchmaking()->SetLobbyData(lobbyId, "isCustom", std::to_string((int)m_activeLobbyCreationInfo.isCustom).c_str()); // bool
		break;
	case EResult::k_EResultNoConnection:
		LOG_WARNING("Failed creating lobby. Returned with failure (No Connection)!");
		break;
	case EResult::k_EResultTimeout:
		LOG_WARNING("Failed creating lobby. Returned with failure (Timeout)!");
		break;
	case EResult::k_EResultFail:
		LOG_WARNING("Failed creating lobby. Returned with failure (Fail)!");
		break;
	case EResult::k_EResultAccessDenied:
		LOG_WARNING("Failed creating lobby. Returned with failure (Denied)!");
		break;
	case EResult::k_EResultLimitExceeded:
		LOG_WARNING("Failed creating lobby. Returned with failure (Limit Exceeded)!");
		break;
	default:
		break;
	}
}

void LobbyManager::OnLobbyEnter(LobbyEnter_t* pCallback)
{
	//bool isServerHost = (m_gameServer.get() != nullptr);
	switch (pCallback->m_EChatRoomEnterResponse)
	{
	case k_EChatRoomEnterResponseSuccess: {
		m_activeLobbyId = pCallback->m_ulSteamIDLobby;

		LOG_MESSAGE("Entered Lobby. LobbyId: " + std::to_string(m_activeLobbyId.ConvertToUint64()));

		// Fetch lobby properties
		m_lobbySettings.playerCapacity = SteamMatchmaking()->GetLobbyMemberLimit(m_activeLobbyId);

		DataDictionary lobbyDataDict = ExtractLobbyData(m_activeLobbyId);
		m_lobbyName = lobbyDataDict.getValueFromKey("name");
		GameModeType gamemode = (GameModeType)lobbyDataDict.getValueFromKey_asInt("gamemode"); // GameModeType
		m_lobbySettings.teams = (gamemode == GameModeType::Teams);
		bool isCustom = lobbyDataDict.getValueFromKey_asBool("isCustom");
		m_lobbySettings.lockedSettings = !isCustom;

		//if (isServerHost) {
		//	// Game server aleady created
		//}
		//else {
		//	// Create GameClient
		//	m_gameClient = std::make_unique<GameClient>();
		//	// Connect to game server
		//	CSteamID lobbyOwnerSteamId = SteamMatchmaking()->GetLobbyOwner(m_activeLobbyId);
		//	m_gameClient->connect(lobbyOwnerSteamId);
		//}

		updateLobbyMembers();

		break;
	}
	case k_EChatRoomEnterResponseError:
		LOG_WARNING("Failed entering lobby! (ResponseError)");
		break;
	default:
		LOG_ERROR("Failed entering lobby. LobbyEnter_t callback returned invalid enter response!");
		break;
	}
}

void LobbyManager::OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback)
{
	if (pCallback->m_bSuccess) {
		if (pCallback->m_ulSteamIDMember == pCallback->m_ulSteamIDLobby) {
			// lobby received update
			LOG_MESSAGE("LobbyDataUpdate received. Lobby Updated.");
		}
		else {
			// member received update
			LOG_MESSAGE("LobbyDataUpdate received. Member Updated: " + std::to_string(pCallback->m_ulSteamIDMember));
			CSteamID memberId = pCallback->m_ulSteamIDMember;

		}
	}
	else {
		LOG_WARNING("Lobby data update failed!");
	}
}

void LobbyManager::OnPersonaStateChange(PersonaStateChange_t* pCallback)
{
	CSteamID steamId(pCallback->m_ulSteamID);
	LOG_MESSAGE("Persona state update received. SteamID: " + std::to_string(pCallback->m_ulSteamID));
	int flags = pCallback->m_nChangeFlags;
	EPersonaChange flagBit = EPersonaChange::k_EPersonaChangeName;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - ChangeName");
		LobbyPlayerInfo* player = getLobbyPlayer(steamId);
		if (player) {
			std::string personaName = SteamFriends()->GetFriendPersonaName(steamId);
			player->m_name = str2wstr(personaName);
			LOG_MESSAGE("Received Persona Name (" + personaName + ") for steamId: " + std::to_string(player->m_steamId.ConvertToUint64()));
		}
	}
	flagBit = EPersonaChange::k_EPersonaChangeStatus;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - ChangeStatus");
	}
	flagBit = EPersonaChange::k_EPersonaChangeComeOnline;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - ComeOnline");
	}
	flagBit = EPersonaChange::k_EPersonaChangeGoneOffline;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - GoneOffline");
	}
	flagBit = EPersonaChange::k_EPersonaChangeGamePlayed;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - GamePlayed");
	}
	flagBit = EPersonaChange::k_EPersonaChangeGameServer;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - GameServer");
	}
	flagBit = EPersonaChange::k_EPersonaChangeAvatar;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - Avatar");
	}
	flagBit = EPersonaChange::k_EPersonaChangeJoinedSource;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - JoinedSource");
	}
	flagBit = EPersonaChange::k_EPersonaChangeLeftSource;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - LeftSource");
	}
	flagBit = EPersonaChange::k_EPersonaChangeRelationshipChanged;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - RelationshipChanged");
	}
	flagBit = EPersonaChange::k_EPersonaChangeNameFirstSet;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - FirstSet");
	}
	//if (flags & EPersonaChange::k_EPersonaChangeFacebookInfo) { // not available

	//}
	flagBit = EPersonaChange::k_EPersonaChangeNickname;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - Nickname");
	}
	flagBit = EPersonaChange::k_EPersonaChangeSteamLevel;
	if (flags & flagBit) {
		flags -= flagBit;
		LOG_MESSAGE(" - SteamLevel");
	}
	if (flags) {
		LOG_MESSAGE("Unhandled persona change flags: " + std::to_string(flags));
	}
}

void LobbyManager::OnLobbyChatMsg(LobbyChatMsg_t* pCallback)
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

LobbyManager::LobbyPlayerInfo* LobbyManager::getLobbyPlayer(CSteamID steamId)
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

CSteamID LobbyManager::getLobbyOwner() const
{
	return SteamMatchmaking()->GetLobbyOwner(m_activeLobbyId);
}

bool LobbyManager::isLobbyOwner() const
{
	return SteamMatchmaking()->GetLobbyOwner(m_activeLobbyId) == SteamUser()->GetSteamID();
}

void LobbyManager::updateLobbyMembers()
{
	std::vector<bool> updatedPlayers;
	updatedPlayers.resize(m_lobbyPlayers.size());

	// fetch lobby members info
	bool addedNewPlayer = false;
	int memberCount = SteamMatchmaking()->GetNumLobbyMembers(m_activeLobbyId);
	for (int iMember = 0; iMember < memberCount; iMember++)
	{
		CSteamID memberId = SteamMatchmaking()->GetLobbyMemberByIndex(m_activeLobbyId, iMember);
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
				int teamIndex = getTeamForNewPlayer();
				newPlayer.setTeam(teamIndex);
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
	if (isLobbyOwner()) {
		if (addedNewPlayer) { // sync to new player
			message_syncLobbySettings(m_lobbySettings);
			message_syncBots();
		}
		if (addedNewPlayer || removedPlayer) {
			syncLobbyMemberInfo();
		}
	}
}

void LobbyManager::syncLobbyMemberInfo()
{
	for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
	{
		const LobbyPlayerInfo& player = m_lobbyPlayers[i];
		// team index
		message_setTeam(player.m_steamId, player.m_teamIndex);
		message_setReadyState(player.m_steamId, player.m_readyState);
	}
}

void LobbyManager::addBot(std::wstring name, int teamIndex)
{
	LobbyPlayerInfo newBot = LobbyPlayerInfo(k_steamIDNil);
	newBot.m_readyState = true;
	newBot.m_isBot = true;
	newBot.m_name = name;
	newBot.setTeam(teamIndex);

	m_botPlayers.push_back(newBot);
}

void LobbyManager::fixPlayerTeams()
{
	bool teams = m_lobbySettings.teams;
	// teams: team index cannot go beyond 4
	// free for all: each player needs unique team indices

	// reset player teams
	for (auto& player : m_lobbyPlayers)
		player.m_teamIndex = -1;
	for (auto& player : m_botPlayers)
		player.m_teamIndex = -1;

	// set player teams
	for (auto& player : m_lobbyPlayers)
	{
		int teamIndex = getTeamForNewPlayer();
		player.setTeam(teamIndex);
		message_setTeam(player.m_steamId, teamIndex);
	}
	// reset bots (client will remove and readd all bots)
	message_clearBots();
	for (auto& player : m_botPlayers)
	{
		int teamIndex = getTeamForNewPlayer();
		player.setTeam(teamIndex);
		message_addBot(player.m_name, player.m_teamIndex);
	}
}

int LobbyManager::getTeamForNewPlayer() const
{
	/*
	* Get team with fewest members
	*/
	bool teams = m_lobbySettings.teams;
	TeamColors teamColors;
	int teamHeadCount[TeamColors::nrOfColors] = { 0 };
	int fewestTeam = -1;
	int teamCount = (teams ? TeamColors::nrOfColors / 2 : TeamColors::nrOfColors);
	for (size_t iTeam = 0; iTeam < teamCount; iTeam++)
	{
		for (size_t iPlayer = 0; iPlayer < m_lobbyPlayers.size(); iPlayer++)
		{
			if (m_lobbyPlayers[iPlayer].m_teamIndex == iTeam)
				teamHeadCount[iTeam]++;
		}
		for (size_t iPlayer = 0; iPlayer < m_botPlayers.size(); iPlayer++)
		{
			if (m_botPlayers[iPlayer].m_teamIndex == iTeam)
				teamHeadCount[iTeam]++;
		}
		if (fewestTeam == -1 || teamHeadCount[iTeam] < teamHeadCount[fewestTeam])
			fewestTeam = (int)iTeam;
	}
	return fewestTeam;
}

void LobbyManager::handleChatMessage(CSteamID steamIdSender, DataStream& message)
{
	int tempType;
	message >> tempType;
	ChatMessageType messageType = (ChatMessageType)tempType;
	LobbyPlayerInfo* sender = getLobbyPlayer(steamIdSender);
	bool validSender = sender != nullptr;
	bool isSender = (getSteamId() == steamIdSender);
	switch (messageType)
	{
	case LobbyManager::SetPlayerTeam: {
		int teamIndex;
		uint64 steamId;
		message >> steamId >> teamIndex;
		LobbyPlayerInfo* player = getLobbyPlayer(steamId);
		if (player) {
			player->setTeam(teamIndex);
		}
		break;
	}
	case LobbyManager::RequestPlayerTeam: {
		if (isLobbyOwner() && validSender) {
			int teamIndex;
			message >> teamIndex;
			message_setTeam(steamIdSender, teamIndex);
		}
		break;
	}
	case LobbyManager::RequestBot: {
		if (isLobbyOwner()) {
			std::wstring name = L"Bot " + std::to_wstring(m_botPlayers.size());
			int teamIndex = getTeamForNewPlayer();

			addBot(name, teamIndex);
			message_addBot(name, teamIndex);
		}
		break;
	}
	case LobbyManager::AddBot: {
		if (!isSender) {
			std::wstring name;
			int teamIndex;
			message >> name >> teamIndex;

			addBot(name, teamIndex);
		}
		break;
	}
	case LobbyManager::ClearBots: {
		if (!isSender) {
			m_botPlayers.clear();
		}
		break;
	}
	case LobbyManager::SyncBots: {
		if (!isLobbyOwner()) {
			std::vector<BotInfo> bots;
			message >> bots;
			m_botPlayers.clear();
			for (auto bot : bots)
				addBot(bot.m_name, bot.m_teamIndex);
		}
		break;
	}
	case LobbyManager::SetReadyState: {
		bool readyState;
		uint64 steamId;
		message >> steamId >> readyState;
		LobbyPlayerInfo* player = getLobbyPlayer(steamId);
		if (player) {
			player->m_readyState = readyState;
		}
		break;
	}
	case LobbyManager::RequestReadyState: {
		if (isLobbyOwner() && validSender) {
			bool readyState;
			message >> readyState;
			message_setReadyState(steamIdSender, readyState);
		}
		break;
	}
	case LobbyManager::SyncLobbySettings: {
		if (!isSender) {
			message >> m_lobbySettings;
		}
		break;
	}
	case LobbyManager::StartCountdown:
		m_lobbyState = LobbyState::Countdown;
		break;
	case LobbyManager::AbortCountdown:
		m_lobbyState = LobbyState::Setup;
		break;
	case LobbyManager::Connect: {
		if (m_lobbyState != LobbyState::Connecting) {
			m_lobbyState = LobbyState::Connecting;
			m_countdownTimer = m_countdownTimerDuration; // reset timer
			if (isLobbyOwner()) {
				SteamMatchmaking()->SetLobbyJoinable(m_activeLobbyId, false);
			}
			Network::getInstance()->networkInitiate();
		}
		break;
	}
	case LobbyManager::StartGame: {
		if (m_lobbyState != LobbyState::InGame) {
			m_lobbyState = LobbyState::InGame;
			if (isLobbyOwner()) {
				SteamMatchmaking()->SetLobbyData(m_activeLobbyId, "inMatch", std::to_string(true).c_str()); // bool
			}
			StartGameEvent event;
			event.dispatch();

			// reset send message switch
			m_sentMessage_startGame = false; 
		}
		break;
	}
	case LobbyManager::Reset: {
		// Reset ready sets
		for (LobbyManager::LobbyPlayerInfo& player : m_lobbyPlayers)
		{
			player.m_readyState = false;
		}
		// Reset game state
		m_lobbyState = LobbyState::Setup;

		if (isLobbyOwner()) {
			SteamMatchmaking()->SetLobbyData(m_activeLobbyId, "inMatch", std::to_string(false).c_str()); // bool
			SteamMatchmaking()->SetLobbyJoinable(m_activeLobbyId, true);
		}

		break;
	}
	default:
		LOG_MESSAGE("Unhandled message type: " + std::to_string(tempType));
		break;
	}
}

void LobbyManager::message_setTeam(CSteamID steamIdTarget, int teamIndex)
{
	DataStream msg;
	msg << ChatMessageType::SetPlayerTeam << steamIdTarget.ConvertToUint64() << teamIndex;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_setReadyState(CSteamID steamIdTarget, bool readyState)
{
	DataStream msg;
	msg << ChatMessageType::SetReadyState << steamIdTarget.ConvertToUint64() << readyState;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_addBot(std::wstring name, int teamIndex)
{
	// sync new bot
	DataStream msg;
	msg << ChatMessageType::AddBot;
	msg << name << teamIndex;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_clearBots()
{
	DataStream msg;
	msg << ChatMessageType::ClearBots;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_syncBots()
{
	DataStream msg;
	msg << ChatMessageType::SyncBots;
	std::vector<BotInfo> bots;
	for (auto info : m_botPlayers)
		bots.push_back(BotInfo{info.m_name, info.m_teamIndex});
	msg << bots;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_syncLobbySettings(const LobbySettings& settings)
{
	DataStream msg;
	msg << ChatMessageType::SyncLobbySettings << settings;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_requestBot()
{
	DataStream msg;
	msg << ChatMessageType::RequestBot;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

LobbyManager::LobbyManager()
{
	EventListener::attach<GameOverEvent>();
}

void LobbyManager::message_startCountdown()
{
	SteamMatchmaking()->SetLobbyJoinable(m_activeLobbyId, false);

	DataStream msg;
	msg << ChatMessageType::StartCountdown;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_abortCountdown()
{
	SteamMatchmaking()->SetLobbyJoinable(m_activeLobbyId, true);

	DataStream msg;
	msg << ChatMessageType::AbortCountdown;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_connect()
{
	DataStream msg;
	msg << ChatMessageType::Connect;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_startGame()
{
	if (!m_sentMessage_startGame) {
		m_sentMessage_startGame = true;
		SteamMatchmaking()->SetLobbyJoinable(m_activeLobbyId, false);

		DataStream msg;
		msg << ChatMessageType::StartGame;
		SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
	}
}

void LobbyManager::message_reset()
{
	DataStream msg;
	msg << ChatMessageType::Reset;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (GameOverEvent::getEventID() == id)
	{
		if (isLobbyOwner()) {
			message_reset();
		}
	}
}

void LobbyManager::clear()
{
	m_activeLobbyId = k_steamIDNil;
	m_activeLobbyCreationInfo = NetShared::LobbyCreationInfo();
	m_lobbyPlayers.clear();
	m_botPlayers.clear();
	m_lobbySettings = LobbySettings();
	m_sentMessage_startGame = false;
	m_lobbyState = LobbyState::Setup;
	m_countdownTimer = m_countdownTimerDuration;
}

std::string LobbyManager::getLobbyName() const
{
	return m_lobbyName;
}

LobbyManager::LobbyState LobbyManager::getLobbyState() const
{
	return m_lobbyState;
}

const LobbySettings& LobbyManager::getLobbySettings() const
{
	return m_lobbySettings;
}

void LobbyManager::setLobbySettings(const LobbySettings& settings)
{
	if (!settings.lockedSettings) {
		bool teamsSwitched = (settings.teams != m_lobbySettings.teams);
		m_lobbySettings = settings;
		message_syncLobbySettings(settings);
		if (isLobbyOwner() && teamsSwitched) {
			// fix player teams
			fixPlayerTeams();
		}
	}
}

CSteamID LobbyManager::getSteamId() const
{
	return SteamUser()->GetSteamID();
}

bool LobbyManager::isInLobby() const
{
	return m_activeLobbyId != k_steamIDNil;
}

std::vector<LobbyManager::LobbyPlayerInfo> LobbyManager::getLobbyPlayers() const
{
	std::vector<LobbyManager::LobbyPlayerInfo> players;
	players.reserve(m_lobbyPlayers.size() + m_botPlayers.size());
	for (auto& player : m_lobbyPlayers)
		players.push_back(player);
	for (auto& player : m_botPlayers)
		players.push_back(player);
	return players;
}

void LobbyManager::createLobby(const NetShared::LobbyCreationInfo& lobbyCreationInfo)
{
	m_activeLobbyCreationInfo = lobbyCreationInfo;
	ELobbyType lobbyType = (lobbyCreationInfo.isPrivate ? ELobbyType::k_ELobbyTypePrivate : ELobbyType::k_ELobbyTypePublic);
	SteamAPICall_t call = SteamMatchmaking()->CreateLobby(lobbyType, (int)lobbyCreationInfo.playerCapacity);
}

void LobbyManager::joinLobby(CLobbyID lobbyId)
{
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		SteamMatchmaking()->JoinLobby(lobbyId);
		LOG_MESSAGE("Joining lobby: " + std::to_string(lobbyId.ConvertToUint64()));
	}
	else {
		LOG_MESSAGE("Failed joining lobby. Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void LobbyManager::leaveLobby()
{
	CLobbyID lobbyId = m_activeLobbyId;
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		LOG_MESSAGE("Leaving lobby: " + std::to_string(lobbyId.ConvertToUint64()));
		SteamMatchmaking()->LeaveLobby(lobbyId);
		clear();
	}
	else {
		LOG_MESSAGE("Failed leaving lobby: Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void LobbyManager::update(double dt)
{
	if (isInLobby()) {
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
			}
			else if (m_lobbyState == LobbyState::Countdown) {
				// update countdown
				float preCountdown = m_countdownTimer;
				m_countdownTimer = max(m_countdownTimer - (float)dt, 0.f);
				if (m_countdownTimer == 0.f && preCountdown > 0) {
					message_connect();
				}
				else {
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
	}
}

void LobbyManager::message_requestTeam(int teamIndex)
{
	DataStream msg;
	msg << ChatMessageType::RequestPlayerTeam << teamIndex;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void LobbyManager::message_requestReadyState(bool readyState)
{
	DataStream msg;
	msg << ChatMessageType::RequestReadyState << readyState;
	SteamMatchmaking()->SendLobbyChatMsg(m_activeLobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}
