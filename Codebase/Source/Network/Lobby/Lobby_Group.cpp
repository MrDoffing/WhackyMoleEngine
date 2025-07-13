#include "pch.h"
#include "Lobby_Group.h"
#include "Network.h"

void Lobby_Group::OnLobbyCreated(LobbyCreated_t* pCallback, bool bIOFailure)
{
	if(bIOFailure)
	{
		LOG_ERROR("Failed creating group lobby. IO Failure!");
		m_lobbyStatus = LobbyStatus::Broken;
		return;
	}
	CLobbyID lobbyId = CSteamID(pCallback->m_ulSteamIDLobby);
	switch (pCallback->m_eResult)
	{
	case EResult::k_EResultOK: {
		LOG_MESSAGE("Group lobby created. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby));
		m_lobbyStatus = LobbyStatus::Partial;
		m_lobbyId = lobbyId;
		SteamMatchmaking()->SetLobbyData(lobbyId, "lobbyType", std::to_string((int)LobbyType::Group).c_str()); // int
	} break;
	case EResult::k_EResultNoConnection:
		LOG_WARNING("Failed creating group lobby. Returned with failure (No Connection)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultTimeout:
		LOG_WARNING("Failed creating group lobby. Returned with failure (Timeout)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultFail:
		LOG_WARNING("Failed creating group lobby. Returned with failure (Fail)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultAccessDenied:
		LOG_WARNING("Failed creating group lobby. Returned with failure (Denied)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultLimitExceeded:
		LOG_WARNING("Failed creating group lobby. Returned with failure (Limit Exceeded)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	default:
		LOG_WARNING("Failed creating group lobby. Unhandled result!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	}
}

void Lobby_Group::OnLobbyEnter(LobbyEnter_t* pCallback)
{
	switch (pCallback->m_EChatRoomEnterResponse)
	{
	case EChatRoomEnterResponse::k_EChatRoomEnterResponseSuccess:
		LOG_MESSAGE("Successfully entered group lobby: " + std::to_string(pCallback->m_ulSteamIDLobby));
		m_lobbyStatus = LobbyStatus::Healthy;
		m_lobbyId = CSteamID(pCallback->m_ulSteamIDLobby);
		updateMembers();
		break;
	default:
		LOG_WARNING("Failed entering group lobby: " + std::to_string(pCallback->m_ulSteamIDLobby) + " with response: " + std::to_string(pCallback->m_EChatRoomEnterResponse));
		break;
	}
}

void Lobby_Group::OnLobbyChatMsg(LobbyChatMsg_t* pCallback)
{
	if (pCallback->m_ulSteamIDLobby != m_lobbyId.ConvertToUint64()) {
		LOG_WARNING("Received chat message for a different lobby. Ignoring.");
		return;
	}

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

void Lobby_Group::OnLobbyChatUpdate(LobbyChatUpdate_t* pCallback)
{
	if (pCallback->m_ulSteamIDLobby != m_lobbyId.ConvertToUint64()) {
		LOG_WARNING("Received chat update for a different lobby. Ignoring.");
		return;
	}

	CSteamID steamIdMember = pCallback->m_ulSteamIDUserChanged;
	switch (pCallback->m_rgfChatMemberStateChange)
	{
	case EChatMemberStateChange::k_EChatMemberStateChangeEntered:
		LOG_MESSAGE("Group member entered: " + std::to_string(steamIdMember.ConvertToUint64()));
		break;
	case EChatMemberStateChange::k_EChatMemberStateChangeLeft: // passthrough
	case EChatMemberStateChange::k_EChatMemberStateChangeDisconnected: // passthrough
	case EChatMemberStateChange::k_EChatMemberStateChangeBanned: // passthrough
	case EChatMemberStateChange::k_EChatMemberStateChangeKicked:
		LOG_MESSAGE("Group member left: " + std::to_string(steamIdMember.ConvertToUint64()));
		break;
	}
	updateMembers();
}

void Lobby_Group::OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback)
{
}

void Lobby_Group::handleChatMessage(CSteamID steamIdSender, DataStream& message)
{
	int tempType;
	message >> tempType;
	const ChatMessageType messageType = (ChatMessageType)tempType;
	const CSteamID ownerId = SteamMatchmaking()->GetLobbyOwner(m_lobbyId);
	const bool isGroupOwner = (steamIdSender == ownerId);
	switch (messageType)
	{
	case ChatMessageType::Command_JoinMatchLobby: {
		uint64 lobbyIdUint64;
		message >> lobbyIdUint64;
		const CLobbyID lobbyIdToJoin(lobbyIdUint64);
		if (!isGroupOwner) {
			// TODO refactor, this is bad architecture.
			Network::getInstance()->getLobbyManager().joinMatchLobby(lobbyIdToJoin);
		}
	} break;
	case ChatMessageType::Command_LeaveMatchLobby: {
		if (!isGroupOwner) {
			// TODO refactor, this is bad architecture.
			Network::getInstance()->getLobbyManager().leaveMatchLobby();
		}
	} break;
	default:
		LOG_MESSAGE("Unhandled message type: " + std::to_string(tempType));
		break;
	}
}

void Lobby_Group::updateMembers()
{
	if (SteamMatchmaking() == nullptr)
		return;
	if (!isInLobby())
		return;

	// Reset member data
	m_members.clear();
	// Add members
	int nrOfMembers = SteamMatchmaking()->GetNumLobbyMembers(m_lobbyId);
	for (size_t i = 0; i < nrOfMembers; i++)
	{
		m_members.push_back(SteamMatchmaking()->GetLobbyMemberByIndex(m_lobbyId, i));
	}
}

void Lobby_Group::command_joinMatchLobby(CLobbyID lobbyId)
{
	DataStream msg;
	msg << ChatMessageType::Command_JoinMatchLobby << lobbyId.ConvertToUint64();
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Group::command_leaveMatchLobby()
{
	DataStream msg;
	msg << ChatMessageType::Command_LeaveMatchLobby;
	SteamMatchmaking()->SendLobbyChatMsg(m_lobbyId, msg.getDataPtr(), (int)msg.getDataSize());
}

void Lobby_Group::createLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	ELobbyType lobbyType = ELobbyType::k_ELobbyTypePrivate;
	SteamAPICall_t call = SteamMatchmaking()->CreateLobby(lobbyType, MAX_PLAYERS_LOBBY);
	I_LobbyCallback::connectCallback_LobbyCreated(call);
}

void Lobby_Group::joinLobby(CLobbyID lobbyId)
{
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		SteamMatchmaking()->JoinLobby(lobbyId);
		LOG_MESSAGE("Joining group lobby: " + std::to_string(lobbyId.ConvertToUint64()));
	}
	else {
		LOG_MESSAGE("Failed joining group lobby. Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void Lobby_Group::leaveLobby()
{
	CLobbyID lobbyId = m_lobbyId;
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		LOG_MESSAGE("Leaving lobby: " + std::to_string(lobbyId.ConvertToUint64()));
		SteamMatchmaking()->LeaveLobby(lobbyId);
		I_Lobby::clear();
	}
	else {
		LOG_MESSAGE("Failed leaving lobby: Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void Lobby_Group::update(double dt)
{
}

void Lobby_Group::imgui_properties()
{
	ImGui::Text("Lobby Group Properties:");
	ImGui::Text(" - Lobby ID: %u", m_lobbyId.ConvertToUint64());
	ImGui::Text(" - Lobby Status: %s", LobbyStatusAsString(m_lobbyStatus).c_str());
	ImGui::Text(" - Members Count: %u", m_members.size());
	for (const auto& member : m_members) {
		std::string personaName = std::string(SteamFriends()->GetFriendPersonaName(member));
		ImGui::Text(" | - Member: %s", personaName.c_str());
	}
}
