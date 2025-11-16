#include "pch.h"
#include "Lobby_Group.h"
#include "Network.h"

void Lobby_Group::OnLobbyCreated(LobbyCreated_t* pCallback, bool bIOFailure)
{
	if (bIOFailure)
	{
		ErrorLogger::logError("Failed creating group lobby. IO Failure!");
		m_lobbyStatus = LobbyStatus::Broken;
		return;
	}
	CLobbyID lobbyId = CSteamID(pCallback->m_ulSteamIDLobby);
	switch (pCallback->m_eResult)
	{
	case EResult::k_EResultOK: {
		ErrorLogger::log("Group lobby created. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby));
		m_lobbyStatus = LobbyStatus::Partial;
		m_lobbyId = lobbyId;
		SteamMatchmaking()->SetLobbyData(lobbyId, "game_version", std::string(GAME_VERSION).c_str()); // string
		SteamMatchmaking()->SetLobbyData(lobbyId, "lobbyType", std::to_string((int)LobbyType::Group).c_str()); // int
		this->setGroupState(GroupState::Idle);
	} break;
	case EResult::k_EResultNoConnection:
		ErrorLogger::logWarning("Failed creating group lobby. Returned with failure (No Connection)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultTimeout:
		ErrorLogger::logWarning("Failed creating group lobby. Returned with failure (Timeout)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultFail:
		ErrorLogger::logWarning("Failed creating group lobby. Returned with failure (Fail)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultAccessDenied:
		ErrorLogger::logWarning("Failed creating group lobby. Returned with failure (Denied)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	case EResult::k_EResultLimitExceeded:
		ErrorLogger::logWarning("Failed creating group lobby. Returned with failure (Limit Exceeded)!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	default:
		ErrorLogger::logWarning("Failed creating group lobby. Unhandled result!");
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	}
}

void Lobby_Group::OnLobbyEnter(LobbyEnter_t* pCallback)
{
	switch (pCallback->m_EChatRoomEnterResponse)
	{
	case EChatRoomEnterResponse::k_EChatRoomEnterResponseSuccess: {
		ErrorLogger::log("Successfully entered group lobby: " + std::to_string(pCallback->m_ulSteamIDLobby));
			m_lobbyStatus = LobbyStatus::Healthy;
		m_lobbyId = CSteamID(pCallback->m_ulSteamIDLobby);
		updateMembers();

		// Verify game version
		const DataDictionary dict = ExtractLobbyData(m_lobbyId);
		std::string groupGameVersion = dict.getValueFromKey("game_version");
		if (groupGameVersion != std::string(GAME_VERSION))
			leaveLobby();

	} break;
	default:
		ErrorLogger::logWarning("Failed entering group lobby: " + std::to_string(pCallback->m_ulSteamIDLobby) + " with response: " + std::to_string(pCallback->m_EChatRoomEnterResponse));
		m_lobbyStatus = LobbyStatus::Broken;
		break;
	}
}

void Lobby_Group::OnLobbyChatMsg(LobbyChatMsg_t* pCallback)
{
	if (pCallback->m_ulSteamIDLobby != m_lobbyId.ConvertToUint64()) {
		ErrorLogger::logWarning("Received chat message for a different lobby. Ignoring.");
		return;
	}

	const size_t dataSize = 4 * 1024; // 4kb
	BYTE data[dataSize];
	CSteamID steamIdSender;
	EChatEntryType type;
	int actualDataSize = SteamMatchmaking()->GetLobbyChatEntry(pCallback->m_ulSteamIDLobby, pCallback->m_iChatID, &steamIdSender, data, dataSize, &type);
	if (type == EChatEntryType::k_EChatEntryTypeChatMsg) {
		/* UNUSED but kept to easily add message functionality */
		//DataStream message;
		//message.append(data, actualDataSize);
		//handleChatMessage(steamIdSender, message);
	}
	else {
		ErrorLogger::log("Unhandled ChatEntryType " + std::to_string(type));
	}
}

void Lobby_Group::OnLobbyChatUpdate(LobbyChatUpdate_t* pCallback)
{
	if (pCallback->m_ulSteamIDLobby != m_lobbyId.ConvertToUint64()) {
		ErrorLogger::logWarning("Received chat update for a different lobby. Ignoring.");
		return;
	}

	CSteamID steamIdMember = pCallback->m_ulSteamIDUserChanged;
	switch (pCallback->m_rgfChatMemberStateChange)
	{
	case EChatMemberStateChange::k_EChatMemberStateChangeEntered:
		ErrorLogger::log("Group member entered: " + std::to_string(steamIdMember.ConvertToUint64()));
		break;
	case EChatMemberStateChange::k_EChatMemberStateChangeLeft: // passthrough
	case EChatMemberStateChange::k_EChatMemberStateChangeDisconnected: // passthrough
	case EChatMemberStateChange::k_EChatMemberStateChangeBanned: // passthrough
	case EChatMemberStateChange::k_EChatMemberStateChangeKicked:
		ErrorLogger::log("Group member left: " + std::to_string(steamIdMember.ConvertToUint64()));
		break;
	}
	updateMembers();
}

void Lobby_Group::OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback)
{
	if (pCallback->m_bSuccess) {
		const bool lobbyUpdated = (pCallback->m_ulSteamIDLobby == pCallback->m_ulSteamIDMember);
		if (lobbyUpdated) { // lobby was updated
			DataDictionary dataDictionary = ExtractLobbyData(pCallback->m_ulSteamIDLobby);
			m_groupState = (GroupState)dataDictionary.getValueFromKey_asInt("groupState", (int)GroupState::Idle); // enum GroupState
			const std::string matchLobbyIdStrValue = dataDictionary.getValueFromKey("matchLobbyId");
			m_matchLobbyId = (matchLobbyIdStrValue == "" ? CLobbyID(k_steamIDNil) : CLobbyID(std::stoull(matchLobbyIdStrValue)));
		}
		else { // member was updated
			// do nothing
		}
	}
}

void Lobby_Group::OnPersonaStateChange(PersonaStateChange_t* pCallback)
{
	CSteamID steamId(pCallback->m_ulSteamID);
	int flags = pCallback->m_nChangeFlags;
	if (flags & EPersonaChange::k_EPersonaChangeName) {
		// fetch name
		auto memberIter = std::find_if(m_members.begin(), m_members.end(), [&](const MemberInfo& member) {
			return member.steamId == steamId;
			});
		if (memberIter != m_members.end()) {
			memberIter->name = SteamFriends()->GetFriendPersonaName(steamId);
		}
	}
}

void Lobby_Group::handleChatMessage(CSteamID steamIdSender, DataStream& message)
{
	/* UNUSED but kept to easily add message functionality */
	//int tempType;
	//message >> tempType;
	//const ChatMessageType messageType = (ChatMessageType)tempType;
	//const CSteamID ownerId = SteamMatchmaking()->GetLobbyOwner(m_lobbyId);
	//const bool isGroupOwner = (getSteamId() == ownerId);
	//switch (messageType)
	//{
	//default:
	//	ErrorLogger::log("Unhandled message type: " + std::to_string(tempType));
	//	break;
	//}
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
		MemberInfo memberInfo;
		// fetch steam id
		const CSteamID memberSteamId = SteamMatchmaking()->GetLobbyMemberByIndex(m_lobbyId, i);
		memberInfo.steamId = memberSteamId;
		// fetch name
		bool waitForCallback = SteamFriends()->RequestUserInformation(memberSteamId, true); // might create callback (PersonaStateChange)
		if (!waitForCallback) {
			const std::string personaName = SteamFriends()->GetFriendPersonaName(memberSteamId);
			memberInfo.name = personaName;
			ErrorLogger::log("Received Persona Name (" + personaName + ") for steamId: " + std::to_string(memberSteamId.ConvertToUint64()));
		}
		// add member
		m_members.push_back(memberInfo);
	}
}

void Lobby_Group::clear()
{
	m_members.clear();
	m_groupState = GroupState::Idle;
	m_matchLobbyId = k_steamIDNil;
	I_Lobby::clear();
}

void Lobby_Group::setGroupState(GroupState state)
{
	if (SteamMatchmaking() && this->isLobbyOwner()) {
		if (m_groupState != state) {
			m_groupState = state;
			SteamMatchmaking()->SetLobbyData(getLobbyId(), "groupState", std::to_string((int)state).c_str()); // int
		}
	}
}

GroupState Lobby_Group::getGroupState() const
{
	return m_groupState;
}

void Lobby_Group::setMatchLobbyId(CLobbyID matchLobbyId)
{
	if (SteamMatchmaking() && this->isLobbyOwner()) {
		if (m_matchLobbyId != matchLobbyId) {
			m_matchLobbyId = matchLobbyId;
			if (matchLobbyId == k_steamIDNil) {
				SteamMatchmaking()->DeleteLobbyData(getLobbyId(), "matchLobbyId");
			}
			else {
				SteamMatchmaking()->SetLobbyData(getLobbyId(), "matchLobbyId", std::to_string(matchLobbyId.ConvertToUint64()).c_str()); // int
			}
		}
	}
}

CLobbyID Lobby_Group::getMatchLobbyId() const
{
	return m_matchLobbyId;
}

LobbyGroupInfo Lobby_Group::getGroupInfo() const
{
	if (this->isInLobby()) {
		LobbyGroupInfo groupInfo;
		groupInfo.isInGroup = true;
		groupInfo.members.reserve(m_members.size());
		for (const auto& member : m_members) {
			groupInfo.members.push_back(member.name);
			groupInfo.steamId.push_back(member.steamId);
		}
		groupInfo.m_groupState = m_groupState;
		return groupInfo;
	}
	else {
		return LobbyGroupInfo();
	}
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
		ErrorLogger::log("Joining group lobby: " + std::to_string(lobbyId.ConvertToUint64()));
	}
	else {
		ErrorLogger::log("Failed joining group lobby. Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void Lobby_Group::leaveLobby()
{
	CLobbyID lobbyId = m_lobbyId;
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		ErrorLogger::log("Leaving lobby: " + std::to_string(lobbyId.ConvertToUint64()));
		SteamMatchmaking()->LeaveLobby(lobbyId);
		this->clear();
	}
	else {
		ErrorLogger::log("Failed leaving lobby: Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}
}

void Lobby_Group::update(float dt)
{
}

void Lobby_Group::imgui_properties()
{
	ImGui::Text("Lobby Group Properties:");
	ImGui::Text(" - Lobby ID: %s", std::to_string(m_lobbyId.ConvertToUint64()).c_str());
	ImGui::Text(" - Lobby Status: %s", LobbyStatusAsString(m_lobbyStatus).c_str());
	ImGui::Text(" - Members Count: %u", m_members.size());
	ImGui::Text(" - Group State: %s", GroupStateAsString(getGroupState()).c_str());
	ImGui::Text(" - Match Lobby Id: %s", std::to_string(getMatchLobbyId().ConvertToUint64()).c_str());
	for (const auto& member : m_members) {
		ImGui::Text(" | - Member: %s", member.name.c_str());
	}
}
