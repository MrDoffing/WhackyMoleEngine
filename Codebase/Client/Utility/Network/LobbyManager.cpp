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
	case k_EChatRoomEnterResponseSuccess:
		//m_gameState = ClientGameState::lobby;
		m_activeLobbyId = pCallback->m_ulSteamIDLobby;

		LOG_MESSAGE("Entered Lobby. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby));

		if (isServerHost) {
			// Game server aleady created
		}
		else {
			// Create GameClient
			m_gameClient = std::make_unique<GameClient>();
			// Connect to game server
			CSteamID lobbyOwnerSteamId = SteamMatchmaking()->GetLobbyOwner(pCallback->m_ulSteamIDLobby);
			m_gameClient->connect(lobbyOwnerSteamId);
		}

		break;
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
		LOG_MESSAGE("Lobby data update received. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby) + " MemberId: " + std::to_string(pCallback->m_ulSteamIDMember));
	}
	else {
		LOG_WARNING("Lobby data update failed!");
	}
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
