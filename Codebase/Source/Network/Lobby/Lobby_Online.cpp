#include "pch.h"
#include "Lobby_Online.h"
#include "GameplayEvents.h"
#include "Network.h"
#include "UIEvents.h"
#include "Localization.h"

void Lobby_Online::OnLobbyCreated(LobbyCreated_t* pCallback, bool bIOFailure)
{
	if (bIOFailure) {
		ErrorLogger::logError("Failed creating lobby. IO Failure!");
		m_lobbyStatus = LobbyStatus::Broken;
		return;
	}
	const CLobbyID lobbyId = CSteamID(pCallback->m_ulSteamIDLobby);
	switch (pCallback->m_eResult)
	{
	case EResult::k_EResultOK: {
		m_lobbyStatus = LobbyStatus::Partial;
		m_lobbyId = lobbyId;
		ErrorLogger::log("Lobby created. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby));
		SteamMatchmaking()->SetLobbyGameServer(lobbyId, INADDR_ANY, SERVER_PORT, lobbyId);
		SteamMatchmaking()->SetLobbyData(lobbyId, "game_version", GAME_VERSION); // string
		SteamMatchmaking()->SetLobbyData(lobbyId, "lobbyType", std::to_string((int)LobbyType::Match).c_str()); // int
		SteamMatchmaking()->SetLobbyData(lobbyId, "name", wstr2str(m_activeLobbyCreationInfo.name).c_str()); // string
		const bool passwordRequired = !m_activeLobbyCreationInfo.password.empty();
		SteamMatchmaking()->SetLobbyData(lobbyId, "passwordRequired", std::to_string((int)passwordRequired).c_str()); // bool
		if (passwordRequired)
			SteamMatchmaking()->SetLobbyData(lobbyId, "password", wstr2str(m_activeLobbyCreationInfo.password).c_str()); // string
		SteamMatchmaking()->SetLobbyData(lobbyId, "inMatch", std::to_string(false).c_str()); // bool
		SteamMatchmaking()->SetLobbyData(lobbyId, "isCustom", std::to_string((int)m_activeLobbyCreationInfo.isCustom).c_str()); // bool
		SteamMatchmaking()->SetLobbyData(lobbyId, "isLockedSettings", std::to_string((int)m_activeLobbyCreationInfo.isLockedSettings).c_str()); // bool
		LobbySettings settings;
		settings.gamemode = m_activeLobbyCreationInfo.gamemode;
		settings.seed = rand();
		writeSettingsToLobbyData(settings);
	} break;
	case EResult::k_EResultNoConnection:
		ErrorLogger::logWarning("Failed creating lobby. Returned with failure (No Connection)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultTimeout:
		ErrorLogger::logWarning("Failed creating lobby. Returned with failure (Timeout)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultFail:
		ErrorLogger::logWarning("Failed creating lobby. Returned with failure (Fail)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultAccessDenied:
		ErrorLogger::logWarning("Failed creating lobby. Returned with failure (Denied)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultLimitExceeded:
		ErrorLogger::logWarning("Failed creating lobby. Returned with failure (Limit Exceeded)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	default:
		ErrorLogger::logWarning("Failed creating lobby. Unhandled result!");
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
		m_isOwner = isLobbyOwner();

		ErrorLogger::log("Entered Lobby. LobbyId: " + std::to_string(m_lobbyId.ConvertToUint64()));


		// Fetch lobby properties
		DataDictionary lobbyDataDict = ExtractLobbyData(m_lobbyId);
		m_lobbyName = lobbyDataDict.getValueFromKey("name");
		m_isCustom = lobbyDataDict.getValueFromKey_asBool("isCustom");
		m_isLockedSettings = lobbyDataDict.getValueFromKey_asBool("isLockedSettings");
		LobbySettings settings = readSettingsFromLobbyData(lobbyDataDict);
		initLobbyBasic(settings);

		// Verify game version
		std::string lobby_game_version = lobbyDataDict.getValueFromKey("game_version");
		if (lobby_game_version != std::string(GAME_VERSION))
			leaveLobby();

		break;
	}
	case k_EChatRoomEnterResponseError:
		ErrorLogger::logWarning("Failed entering lobby! (ResponseError)");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	default:
		ErrorLogger::logError("Failed entering lobby. LobbyEnter_t callback returned invalid enter response!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	}
}

void Lobby_Online::OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback)
{
	ErrorLogger::log("LobbyDataUpdate: " + std::to_string(pCallback->m_ulSteamIDLobby));
	if (pCallback->m_bSuccess) {
		if (pCallback->m_ulSteamIDMember == pCallback->m_ulSteamIDLobby) {
			// lobby received update
			ErrorLogger::log(" - Lobby Data Updated");
			onLobbyDataUpdate();
		}
		else {
			// member received update
			ErrorLogger::log(" - Member Updated: " + std::to_string(pCallback->m_ulSteamIDMember));
			CSteamID memberId = pCallback->m_ulSteamIDMember;
			onMemberUpdate(memberId);
			// Handle owner migration
			if (m_isOwner != isLobbyOwner()) {
				m_isOwner = isLobbyOwner();
				onOwnerMigration(m_isOwner);
			}
		}
	}
	else {
		ErrorLogger::logWarning(" - Update failed!");
	}
}

void Lobby_Online::OnPersonaStateChange(PersonaStateChange_t* pCallback)
{
	CSteamID steamId(pCallback->m_ulSteamID);
	int flags = pCallback->m_nChangeFlags;
	if (flags & EPersonaChange::k_EPersonaChangeName) {
		onMemberChangeName(steamId);
		const std::string personaName = SteamFriends()->GetFriendPersonaName(steamId);
		ErrorLogger::log("Received Persona Name (" + personaName + ") for steamId: " + std::to_string(steamId.ConvertToUint64()));
	}
}

void Lobby_Online::onLobbyDataUpdate()
{
	if (!isLobbyOwner()) {
		const DataDictionary dictData = ExtractLobbyData(m_lobbyId);
		const LobbySettings settings = readSettingsFromLobbyData(dictData);
		bool gamemodeChanged_unused;
		m_lobbyBasic.setLobbySettings(settings, gamemodeChanged_unused);
	}
}

void Lobby_Online::onMemberUpdate(CSteamID steamId)
{
}

void Lobby_Online::onMemberJoined(CSteamID steamId)
{
	if (isLobbyOwner()) {
		if (m_lobbyBasic.isLobbyFull()) {
			// remove bot
			if (!m_lobbyBasic.m_lobbyBots.empty()) {
				m_lobbyBasic.removeBot(m_lobbyBasic.m_lobbyBots[0].m_name);
				message_syncBots();
			}
		}

		if (m_lobbyBasic.addMember(steamId)) {
			// Fetch name
			requestMemberName(steamId);
		}
		// Sync data to all members (new member need all data)
		message_syncTeamInfo();
		message_syncMembers();
		message_syncBots();
	}
}

void Lobby_Online::onMemberLeft(CSteamID steamId)
{
	m_lobbyBasic.removeMember(steamId);
	// sync 
	message_syncMembers();
}

void Lobby_Online::onMemberChangeName(CSteamID steamId)
{
	LobbyBasic::PlayerInfo* playerInfo = m_lobbyBasic.getMember(steamId);
	if (playerInfo) {
		const std::string personaName = SteamFriends()->GetFriendPersonaName(steamId);
		playerInfo->m_name = str2wstr(personaName);
	}
}

void Lobby_Online::onOwnerMigration(bool isNewOwner)
{
	if (isNewOwner) {
		// Store previous data
		const std::vector<SyncMembersData> preMembers = m_lobbyBasic.getSyncMemberInfo();
		const std::vector<SyncBotsData> preBots = m_lobbyBasic.getSyncBotInfo();
		const std::vector<SyncTeamsData> preTeams = m_lobbyBasic.getSyncTeamInfo();
		// Setup new lobby
		m_lobbyBasic = LobbyBasic();
		const DataDictionary lobbyDataDict = ExtractLobbyData(m_lobbyId);
		const LobbySettings settings = readSettingsFromLobbyData(lobbyDataDict);
		m_lobbyBasic.m_lobbySettings = settings;
		m_lobbyBasic.initLobbyTeams();

		int memberCount = SteamMatchmaking()->GetNumLobbyMembers(m_lobbyId);
		for (int iMember = 0; iMember < memberCount; iMember++)
		{
			CSteamID memberId = SteamMatchmaking()->GetLobbyMemberByIndex(m_lobbyId, iMember);
			onMemberJoined(memberId);
		}
		// Fix teams
		for (size_t i = 0; i < preTeams.size(); i++)
		{
			const SyncTeamsData& data = preTeams[i];
			m_lobbyBasic.setTeamName(static_cast<int>(i), data.m_teamName);
			m_lobbyBasic.setTeamColor(static_cast<int>(i), data.m_teamColor);
		}
		// Fix members
		for (const SyncMembersData& data : preMembers)
		{
			LobbyBasic::PlayerInfo* member = m_lobbyBasic.getMember(data.m_steamId);
			if (member) {
				member->m_readyState = data.m_readyState;
				member->m_loadout = data.m_loadout;
				m_lobbyBasic.setTeamForMember(member->m_steamId, data.m_teamIndex);
			}
		}
		// Fix bots
		for (const SyncBotsData& data : preBots)
		{
			m_lobbyBasic.addBot(data.m_name, data.m_teamIndex, data.m_loadout);
		}
		// Refetch names
		for (const LobbyBasic::PlayerInfo& player : m_lobbyBasic.m_lobbyMembers)
			requestMemberName(player.m_steamId);
	}
}

void Lobby_Online::requestMemberName(CSteamID steamId)
{
	const bool waitForCallback = SteamFriends()->RequestUserInformation(steamId, true); // might create callback (PersonaStateChange)
	if (!waitForCallback)
		onMemberChangeName(steamId);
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
		ErrorLogger::log("Unhandled ChatEntryType " + std::to_string(type));
	}
}

void Lobby_Online::OnLobbyChatUpdate(LobbyChatUpdate_t* pCallback)
{
	ErrorLogger::log("OnLobbyChatUpdate:" + std::to_string(pCallback->m_ulSteamIDLobby));
	ErrorLogger::log(" - Owner:" + std::to_string(SteamMatchmaking()->GetLobbyOwner(pCallback->m_ulSteamIDLobby).ConvertToUint64()));
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeEntered) {
		// player entered lobby
		CSteamID steamIdNewMember = pCallback->m_ulSteamIDUserChanged;
		ErrorLogger::log(" - Player entered lobby: " + std::to_string(steamIdNewMember.ConvertToUint64()));
		onMemberJoined(pCallback->m_ulSteamIDUserChanged);
	}
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeLeft) {
		CSteamID steamIdLeftMember = pCallback->m_ulSteamIDUserChanged;
		ErrorLogger::log(" - Player left lobby: " + std::to_string(steamIdLeftMember.ConvertToUint64()));
		onMemberLeft(pCallback->m_ulSteamIDUserChanged);
	}
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeDisconnected) {
		CSteamID steamIdDisconnectedMember = pCallback->m_ulSteamIDUserChanged;
		ErrorLogger::log(" - Player disconnected from lobby: " + std::to_string(steamIdDisconnectedMember.ConvertToUint64()));
		onMemberLeft(pCallback->m_ulSteamIDUserChanged);
	}
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeKicked) {
		CSteamID steamIdKickedMember = pCallback->m_ulSteamIDUserChanged;
		ErrorLogger::log(" - Player kicked from lobby: " + std::to_string(steamIdKickedMember.ConvertToUint64()));
		onMemberLeft(pCallback->m_ulSteamIDUserChanged);
	}
	if (pCallback->m_rgfChatMemberStateChange & EChatMemberStateChange::k_EChatMemberStateChangeBanned) {
		CSteamID steamIdBannedMember = pCallback->m_ulSteamIDUserChanged;
		ErrorLogger::log(" - Player banned from lobby: " + std::to_string(steamIdBannedMember.ConvertToUint64()));
		onMemberLeft(pCallback->m_ulSteamIDUserChanged);
	}
}

bool Lobby_Online::getLobbyPlayer(CSteamID steamId, LobbyPlayerInfo& player) const
{
	return m_lobbyBasic.getLobbyMember(steamId, player);
}

std::vector<LobbyTeamInfo> Lobby_Online::getLobbyTeams() const
{
	return m_lobbyBasic.m_lobbyTeams;
}

CSteamID Lobby_Online::getLobbyOwner() const
{
	return SteamMatchmaking()->GetLobbyOwner(m_lobbyId);
}

bool Lobby_Online::isLobbyOwner() const
{
	return getSteamId() == getLobbyOwner();
}

void Lobby_Online::initLobbyBasic(const LobbySettings& settings)
{
	m_lobbyBasic = LobbyBasic();
	m_lobbyBasic.m_lobbySettings = settings;
	m_lobbyBasic.initLobbyTeams();

	int memberCount = SteamMatchmaking()->GetNumLobbyMembers(m_lobbyId);
	for (int iMember = 0; iMember < memberCount; iMember++)
	{
		CSteamID memberId = SteamMatchmaking()->GetLobbyMemberByIndex(m_lobbyId, iMember);
		onMemberJoined(memberId);
	}
}

void Lobby_Online::handleChatMessage(CSteamID steamIdSender, DataStream& message)
{
	int tempType;
	message >> tempType;
	ChatMessageType messageType = (ChatMessageType)tempType;
	LobbyBasic::PlayerInfo* sender = m_lobbyBasic.getMember(steamIdSender);
	bool validSender = (sender != nullptr);
	bool isSender = (getSteamId() == steamIdSender);
	switch (messageType)
	{
	case Lobby_Online::RequestPlayerTeam: {
		if (isLobbyOwner() && validSender) {
			int teamIndex;
			message >> teamIndex;
			if (m_lobbyBasic.setTeamForMember(steamIdSender, teamIndex))
				message_syncMembers();
		}
		break;
	}
	case Lobby_Online::RequestTimeLimit: {
		size_t duration = 0;
		message >> duration;
		m_enableTimeLimit = true;
		m_countdownTimer = static_cast<float>(duration);
		break;
	}
	case Lobby_Online::RequestPlayerColor: {
		const bool isTeams = m_lobbyBasic.m_lobbySettings.isTeams(); // may only request colors if free for all
		if (isLobbyOwner() && validSender && !isTeams) {
			TeamVariables::ColorType desiredColor;
			message >> desiredColor;
			if (m_lobbyBasic.swapColorToTeam(sender->m_teamIndex, desiredColor))
				message_syncTeamInfo();
		}
		break;
	}
	case Lobby_Online::RequestBot: {
		if (isLobbyOwner()) {
			if (!m_lobbyBasic.isLobbyFull()) {
				m_lobbyBasic.addRandomBot();
				message_syncBots();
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
			m_lobbyBasic.removeBot(botName);
			message_syncBots();
		}
		break;
	}
	case Lobby_Online::SyncBots: {
		if (!isLobbyOwner()) {
			std::vector<SyncBotsData> botsData;
			message >> botsData;
			m_lobbyBasic.setBots(botsData);
		}
		break;
	}
	case Lobby_Online::SyncTeamInfo: {
		if (!isLobbyOwner()) {
			std::vector<SyncTeamsData> teamsData;
			message >> teamsData;
			m_lobbyBasic.setTeams(teamsData);
		}
		break;
	}
	case Lobby_Online::SyncMembers: {
		if (!isLobbyOwner()) {
			std::vector<SyncMembersData> membersData;
			message >> membersData;
			m_lobbyBasic.setMembers(membersData);
			// Refetch names
			for (const LobbyBasic::PlayerInfo& player : m_lobbyBasic.m_lobbyMembers)
				requestMemberName(player.m_steamId);
		}
		break;
	}
	case Lobby_Online::RequestReadyState: {
		if (isLobbyOwner() && validSender) {
			bool readyState;
			message >> readyState;
			bool lockedReadyState = (m_lobbyState == LobbyState::Countdown && m_enableTimeLimit); // lock ready state if countdown is active and lobby has time limit
			if (!lockedReadyState) {
				sender->m_readyState = readyState;
				message_syncMembers();
			}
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
		m_lobbyBasic.resetReadyStates();
		// Reset game state
		m_lobbyState = LobbyState::Setup;

		m_enableTimeLimit = false; // disable time limit (might cause issues if kept true)

		if (isLobbyOwner()) {
			SteamMatchmaking()->SetLobbyData(m_lobbyId, "inMatch", std::to_string(false).c_str()); // bool

			// Update seed for next match
			m_lobbyBasic.m_lobbySettings.seed = rand();
			writeSettingsToLobbyData(m_lobbyBasic.m_lobbySettings);

			// Note: Custom lobbies will return to lobby when match is over but quickplay/matchmaking will not return.
			//		 Player's matchmaking shall not accidently join an ended game.
			if (m_isCustom)
				SteamMatchmaking()->SetLobbyJoinable(m_lobbyId, true);
		}

		break;
	}
	default:
		ErrorLogger::log("Unhandled message type: " + std::to_string(tempType));
		break;
	}
}

void Lobby_Online::message_syncBots()
{
	const std::vector<SyncBotsData> data = m_lobbyBasic.getSyncBotInfo();
	DataStream msg;
	msg << ChatMessageType::SyncBots << data;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::message_syncTeamInfo()
{
	const std::vector<SyncTeamsData> data = m_lobbyBasic.getSyncTeamInfo();
	DataStream msg;
	msg << ChatMessageType::SyncTeamInfo << data;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::message_syncMembers()
{
	const std::vector<SyncMembersData> data = m_lobbyBasic.getSyncMemberInfo();
	DataStream msg;
	msg << ChatMessageType::SyncMembers << data;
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
	msg << ChatMessageType::RequestKickBot << botName;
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
	m_lobbyBasic.clear();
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
	return m_lobbyBasic.m_lobbySettings;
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
		bool gamemodeChanged;
		if (m_lobbyBasic.setLobbySettings(settings, gamemodeChanged)) {
			writeSettingsToLobbyData(m_lobbyBasic.m_lobbySettings);
			if (gamemodeChanged) {
				// sync everything
				message_syncTeamInfo();
				message_syncMembers();
				message_syncBots();
			}
		}
	}
}

void Lobby_Online::writeSettingsToLobbyData(const LobbySettings& settings) const
{
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.locked", std::to_string(settings.settingLocked).c_str()); // bool
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.gameTime", std::to_string(settings.gameTime).c_str()); // int
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.pointsGoal", std::to_string(settings.pointsGoal).c_str()); // int
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.numberOfCarts", std::to_string(settings.numberOfCarts).c_str()); // int
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.pointsPerCart", std::to_string(settings.pointsPerCart).c_str()); // int
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.cartRespawnTime", std::to_string(settings.cartRespawnTime).c_str()); // int
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.wormCount", std::to_string(settings.wormCount).c_str()); // int
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.mineralDensity", std::to_string(settings.mineralDensity).c_str()); // int
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.mapsize", std::to_string(settings.mapsize).c_str()); // float
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.hotSpotFrequency", std::to_string(settings.hotSpotFrequency).c_str()); // int
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.powerUpFrequency", std::to_string(settings.powerUpFrequency).c_str()); // int
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.seed", std::to_string(settings.seed).c_str()); // uint32
	SteamMatchmaking()->SetLobbyData(m_lobbyId, "settings.gamemode", std::to_string((int)settings.gamemode).c_str()); // int
}

LobbySettings Lobby_Online::readSettingsFromLobbyData(const DataDictionary& dict) const
{
	LobbySettings settings;
	settings.settingLocked = dict.getValueFromKey_asBool("settings.locked", settings.settingLocked);
	settings.gameTime = dict.getValueFromKey_asInt("settings.gameTime", settings.gameTime);
	settings.pointsGoal = dict.getValueFromKey_asInt("settings.pointsGoal", settings.pointsGoal);
	settings.numberOfCarts = dict.getValueFromKey_asInt("settings.numberOfCarts", settings.numberOfCarts);
	settings.pointsPerCart = dict.getValueFromKey_asInt("settings.pointsPerCart", settings.pointsPerCart);
	settings.cartRespawnTime = dict.getValueFromKey_asInt("settings.cartRespawnTime", settings.cartRespawnTime);
	settings.wormCount = dict.getValueFromKey_asInt("settings.wormCount", settings.wormCount);
	settings.mineralDensity = dict.getValueFromKey_asInt("settings.mineralDensity", settings.mineralDensity);
	settings.mapsize = dict.getValueFromKey_asFloat("settings.mapsize", settings.mapsize);
	settings.hotSpotFrequency = dict.getValueFromKey_asInt("settings.hotSpotFrequency", settings.hotSpotFrequency);
	settings.powerUpFrequency = dict.getValueFromKey_asInt("settings.powerUpFrequency", settings.powerUpFrequency);
	settings.seed = (uint32_t)dict.getValueFromKey_asInt("settings.seed", (int)settings.seed);
	settings.gamemode = (GameModeType)dict.getValueFromKey_asInt("settings.gamemode", (int)settings.gamemode);
	return settings;
}

std::vector<LobbyPlayerInfo> Lobby_Online::getLobbyPlayers() const
{
	return m_lobbyBasic.getLobbyPlayers();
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
		ErrorLogger::log("Joining lobby: " + std::to_string(lobbyId.ConvertToUint64()));
	}
	else {
		ErrorLogger::log("Failed joining lobby. Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void Lobby_Online::leaveLobby()
{
	CLobbyID lobbyId = m_lobbyId;
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		ErrorLogger::log("Leaving lobby: " + std::to_string(lobbyId.ConvertToUint64()));
		SteamMatchmaking()->LeaveLobby(lobbyId);
		Lobby_Online::clear();
	}
	else {
		ErrorLogger::log("Failed leaving lobby: Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void Lobby_Online::update(float dt)
{
	if (isInLobby() && getStatus() == LobbyStatus::Healthy) {
		if (isLobbyOwner()) {
			if (m_lobbyState == LobbyState::Setup) {
				// handle countdown start
				if (m_lobbyBasic.isMembersReady()) {
					message_startCountdown();
				}
				if (m_enableTimeLimit) {
					m_countdownTimer = max(m_countdownTimer - dt, 0.f);
					if (m_countdownTimer < m_countdownTimerDuration) {
						message_startCountdown();
					}
				}
			}
			else if (m_lobbyState == LobbyState::Countdown) {
				// update countdown
				float preCountdown = m_countdownTimer;
				m_countdownTimer = max(m_countdownTimer - dt, 0.f);
				if (m_countdownTimer == 0.f && preCountdown > 0) {
					message_connect();
				}
				else {
					// Note: Aborting is disabled when time limit is enabled
					//		 Unsure how to handle this behaviour.
					if (!m_enableTimeLimit) {
						// handle countdown abort
						if (!m_lobbyBasic.isMembersReady()) {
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
				m_countdownTimer = max(m_countdownTimer - dt, 0.f);
			}
			else if (m_lobbyState == LobbyState::Countdown) {
				m_countdownTimer = max(m_countdownTimer - dt, 0.f);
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
	msg << ChatMessageType::RequestPlayerColor << color;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Online::requestReadyState(bool readyState)
{
	DataStream msg;
	msg << ChatMessageType::RequestReadyState << readyState;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}
