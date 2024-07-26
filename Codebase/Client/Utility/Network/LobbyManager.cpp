#include "pch.h"
#include "LobbyManager.h"

void LobbyManager::OnLobbyCreated(LobbyCreated_t* pCallback)
{
	CLobbyID lobbyId = CSteamID(pCallback->m_ulSteamIDLobby);
	switch (pCallback->m_eResult)
	{
	case EResult::k_EResultOK:
		LOG_MESSAGE("Lobby created. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby));
		m_gameServer = std::make_unique<GameServer>();
		SteamMatchmaking()->SetLobbyGameServer(lobbyId, INADDR_ANY, SERVER_PORT, lobbyId);
		SteamMatchmaking()->SetLobbyData(lobbyId, "name", wstr2str(m_activeLobbyCreationInfo.name).c_str()); // string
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
	bool isServerHost = (m_gameServer.get() != nullptr);
	switch (pCallback->m_EChatRoomEnterResponse)
	{
	case k_EChatRoomEnterResponseSuccess: {
		m_activeLobbyId = pCallback->m_ulSteamIDLobby;

		LOG_MESSAGE("Entered Lobby. LobbyId: " + std::to_string(m_activeLobbyId.ConvertToUint64()));

		if (isServerHost) {
			// Game server aleady created
		}
		else {
			// Create GameClient
			m_gameClient = std::make_unique<GameClient>();
			// Connect to game server
			CSteamID lobbyOwnerSteamId = SteamMatchmaking()->GetLobbyOwner(m_activeLobbyId);
			m_gameClient->connect(lobbyOwnerSteamId);
		}

		// fetch lobby members info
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
			updateLobbyMembers();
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
		PlayerInfo* player = getPlayer(steamId);
		if (player) {
			std::string personaName = SteamFriends()->GetFriendPersonaName(steamId);
			player->m_name = personaName;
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

LobbyManager::PlayerInfo* LobbyManager::getPlayer(CSteamID steamId)
{
	for (size_t i = 0; i < m_players.size(); i++)
	{
		if (m_players[i].m_steamId == steamId)
		{
			return &m_players[i];
		}
	}
	return nullptr;
}

void LobbyManager::updateLobbyMembers()
{
	std::vector<PlayerInfo> newPlayerList;

	// fetch lobby members info
	int memberCount = SteamMatchmaking()->GetNumLobbyMembers(m_activeLobbyId);
	newPlayerList.reserve(memberCount);
	for (int i = 0; i < memberCount; i++)
	{
		CSteamID memberId = SteamMatchmaking()->GetLobbyMemberByIndex(m_activeLobbyId, i);
		PlayerInfo* player = getPlayer(memberId);
		if (player == nullptr) {
			// create player
			PlayerInfo newPlayer(memberId);
			// update info
			bool waitForCallback = SteamFriends()->RequestUserInformation(memberId, true); // might create callback (PersonaStateChange)
			if (!waitForCallback) {
				std::string personaName = SteamFriends()->GetFriendPersonaName(memberId);
				newPlayer.m_name = personaName;
				LOG_MESSAGE("Received Persona Name (" + personaName + ") for steamId: " + std::to_string(memberId.ConvertToUint64()));
			}
			// add player to list
			newPlayerList.push_back(newPlayer);
		}
		else {
			// already exist, preserve player
			newPlayerList.push_back(*player);
		}
	}

	// Replace player list
	m_players = newPlayerList;
}

ClientID LobbyManager::getClientId() const
{
	if (m_gameServer)
		return m_gameServer->getClientId();
	else if (m_gameClient)
		return m_gameClient->getClientId();
	return CLIENT_ID_NULL;
}

CSteamID LobbyManager::getSteamId() const
{
	return SteamUser()->GetSteamID();
}

bool LobbyManager::isInLobby() const
{
	return m_activeLobbyId != k_steamIDNil;
}

const std::vector<LobbyManager::PlayerInfo>& LobbyManager::getPlayers() const
{
	return m_players;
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
		lobbyId = k_steamIDNil;
	}
	else {
		LOG_MESSAGE("Failed leaving lobby: Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void LobbyManager::update(double dt)
{
	if (isInLobby()) {
		updateLobbyMembers();
	}
}
