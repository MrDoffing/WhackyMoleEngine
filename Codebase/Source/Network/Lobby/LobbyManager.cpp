#include "pch.h"
#include "LobbyManager.h"

#include "Lobby_None.h"
#include "Lobby_Sandbox.h"
#include "Lobby_Online.h"
#include "Lobby_Group.h"

#include <isteamutils.h>

I_LobbyMatch& LobbyManager::getActive() const
{
	return *m_lobbyTypes[(int)m_type];
}

void LobbyManager::OnGameLobbyJoinRequest(GameLobbyJoinRequested_t* pCallback) {
	const DataDictionary lobbyDataDictionary = ExtractLobbyData(pCallback->m_steamIDLobby);
	LobbyType lobbyType = (LobbyType)lobbyDataDictionary.getValueFromKey_asInt("lobbyType", -1);
	if ((int)lobbyType == -1)
	{
		LOG_WARNING("Received GameLobbyJoinRequest with invalid lobby type. LobbyId: " + std::to_string(pCallback->m_steamIDLobby.ConvertToUint64()));
		return;
	}

	switch (lobbyType)
	{
	case LobbyType::Group: {
		if (m_lobbyGroup->isInLobby()) {
			// If we are already in a group lobby, leave and join new one
			m_lobbyGroup->leaveLobby();
		}
		// Handle the group lobby join request
		const CLobbyID lobbyId = pCallback->m_steamIDLobby;
		m_lobbyGroup->joinLobby(lobbyId);
	} break;
	case LobbyType::Match: {
		if (getType() == LobbyMatchType::Online) {
			// If we are already in a match lobby, leave and join new one
			leaveMatchLobby();
		}
		// Handle the match lobby join request
		const CLobbyID lobbyId = pCallback->m_steamIDLobby;
		joinMatchLobby(lobbyId);
	} break;
	default:
		break;
	}
}

void LobbyManager::OnLobbyEnter(LobbyEnter_t* pCallback)
{
	bool joinWithGroup = false;
	const CLobbyID lobbyId = pCallback->m_ulSteamIDLobby;
	I_LobbyCallback* pLobby = nullptr;
	if (lobbyId == m_lobbyGroup->getLobbyId()) { // use group lobby
		pLobby = m_lobbyGroup.get();
	}
	else if (lobbyId == m_lobbyTypes[(int)LobbyMatchType::Online]->getLobbyId()) { // use match lobby
		pLobby = m_lobbyOnline; 
		joinWithGroup = true;
	}
	else { // lobby with matching id not found, use meta data 'lobbyType' to determine if group or match.
		const DataDictionary lobbyDataDictionary = ExtractLobbyData(lobbyId);
		LobbyType lobbyType = (LobbyType)lobbyDataDictionary.getValueFromKey_asInt("lobbyType", -1);
		if ((int)lobbyType == -1)
		{
			LOG_WARNING("Received OnLobbyEnter with invalid lobby type. LobbyId: " + std::to_string(lobbyId.ConvertToUint64()));
		}
		else {
			switch (lobbyType)
			{
			case LobbyType::Group: {
				pLobby = m_lobbyGroup.get();
			} break;
			case LobbyType::Match: {
				pLobby = m_lobbyOnline;
				joinWithGroup = true;
			} break;
			default:
				break;
			}
		}
	}
	// Handle event
	if(pLobby)
		pLobby->OnLobbyEnter(pCallback);
	else {
		// Something went wrong
		LOG_MESSAGE("Leaving lobby: " + std::to_string(lobbyId.ConvertToUint64()));
		SteamMatchmaking()->LeaveLobby(lobbyId);
	}

	// handle group join
	if (joinWithGroup && m_lobbyGroup->isInLobby() && m_lobbyGroup->isLobbyOwner()) {
		m_lobbyGroup->command_joinMatchLobby(pCallback->m_ulSteamIDLobby);
	}
}

void LobbyManager::OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback)
{
	I_LobbyCallback* pLobby = getLobbyCallback(pCallback->m_ulSteamIDLobby);
	if (pLobby)
		pLobby->OnLobbyDataUpdate(pCallback);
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
		//LobbyPlayerInfo* player = getLobbyPlayer(steamId);
		//if (player) {
		//	std::string personaName = SteamFriends()->GetFriendPersonaName(steamId);
		//	player->m_name = str2wstr(personaName);
		//	LOG_MESSAGE("Received Persona Name (" + personaName + ") for steamId: " + std::to_string(player->m_steamId.ConvertToUint64()));
		//}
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
	I_LobbyCallback* pLobby = getLobbyCallback(pCallback->m_ulSteamIDLobby);
	if (pLobby)
		pLobby->OnLobbyChatMsg(pCallback);
}

void LobbyManager::OnLobbyChatUpdate(LobbyChatUpdate_t* pCallback)
{
	I_LobbyCallback* pLobby = getLobbyCallback(pCallback->m_ulSteamIDLobby);
	if (pLobby)
		pLobby->OnLobbyChatUpdate(pCallback);
}

I_LobbyCallback* LobbyManager::getLobbyCallback(CLobbyID lobbyId)
{
	I_LobbyCallback* pLobby = nullptr;
	if (lobbyId == m_lobbyGroup->getLobbyId())
		pLobby = m_lobbyGroup.get();
	else if (lobbyId == m_lobbyTypes[(int)LobbyMatchType::Online]->getLobbyId())
		pLobby = m_lobbyOnline;
	return pLobby;
}

void LobbyManager::handleNonGroupHostExecutiveCall()
{
	// Handle group member integrity
	if (m_lobbyGroup->isInLobby() && !m_lobbyGroup->isLobbyOwner()) {
		// Not allowed as non-host member to make matchmaking calls.
		m_lobbyGroup->leaveLobby();
		LOG_MESSAGE("Non-host member made executive call. Leaving group!");
	}
}

bool LobbyManager::isConnectedToLobby() const
{
	return getActive().isInLobby();
}

LobbyStatus LobbyManager::getLobbyStatus() const
{
	return getActive().getStatus();
}

LobbyMatchType LobbyManager::getType() const
{
	return m_type;
}

I_LobbyMatchCom& LobbyManager::getLobby() const
{
	return getActive();
}

void LobbyManager::joinMatchLobby(CLobbyID id)
{
	if (m_type != LobbyMatchType::None)
		leaveMatchLobby(); // leave if already in lobby

	this->handleNonGroupHostExecutiveCall();

	m_type = LobbyMatchType::Online;
	getActive().joinLobby(id);
}

void LobbyManager::leaveMatchLobby()
{
	getActive().leaveLobby();

	this->handleNonGroupHostExecutiveCall();

	// handle group leave
	if (m_type == LobbyMatchType::Online && m_lobbyGroup->isInLobby() && m_lobbyGroup->isLobbyOwner()) {
		m_lobbyGroup->command_leaveMatchLobby();
	}

	m_type = LobbyMatchType::None;
}

void LobbyManager::createMatchLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	if (m_type != LobbyMatchType::None)
		leaveMatchLobby(); // leave if already in lobby

	this->handleNonGroupHostExecutiveCall();

	m_type = LobbyMatchType::Online;
	getActive().createLobby(lobbyCreationInfo);
}

void LobbyManager::createLobby_Sandbox()
{
	if (m_type != LobbyMatchType::None)
		leaveMatchLobby(); // leave if already in lobby

	LobbyCreationInfo lobbyCreationInfo;
	lobbyCreationInfo.gamemode = GameModeType::FFA8P;
	lobbyCreationInfo.isCustom = true;
	lobbyCreationInfo.isPrivate = true;
	lobbyCreationInfo.isLockedSettings = false;
	lobbyCreationInfo.name = L"Sandbox";

	m_type = LobbyMatchType::Sandbox;
	getActive().createLobby(lobbyCreationInfo);
}

void LobbyManager::inviteToMatchLobby()
{
	const bool validLobby = getActive().isInLobby() && getActive().getLobbyId().IsLobby() && getActive().getLobbyId().IsValid();
	if (SteamFriends() && validLobby)
		SteamFriends()->ActivateGameOverlayInviteDialog(getActive().getLobbyId());
}

void LobbyManager::inviteToMatchLobby(CSteamID steamIdInvitee)
{
	const bool validLobby = getActive().isInLobby() && getActive().getLobbyId().IsLobby() && getActive().getLobbyId().IsValid();
	if (SteamMatchmaking() && validLobby)
		SteamMatchmaking()->InviteUserToLobby(getActive().getLobbyId(), steamIdInvitee);
	else
		LOG_WARNING("Cannot invite friend to match lobby, not in a match lobby.");
}

void LobbyManager::createGroupLobby()
{
	if (m_lobbyGroup->isInLobby())
		m_lobbyGroup->leaveLobby();
	m_lobbyGroup->createLobby(LobbyCreationInfo());
}

void LobbyManager::leaveGroupLobby()
{
	m_lobbyGroup->leaveLobby();
}

void LobbyManager::inviteToGroupLobby()
{
	if (SteamFriends() && m_lobbyGroup->isInLobby())
		SteamFriends()->ActivateGameOverlayInviteDialog(m_lobbyGroup->getLobbyId());
}

void LobbyManager::inviteToGroupLobby(CSteamID steamIdInvitee)
{
	if(SteamMatchmaking() && m_lobbyGroup->isInLobby())
		SteamMatchmaking()->InviteUserToLobby(m_lobbyGroup->getLobbyId(), steamIdInvitee);
	else
		LOG_WARNING("Cannot invite friend to group lobby, not in a group lobby.");
}

void LobbyManager::update(double dt)
{
	getActive().update(dt);
	m_lobbyGroup->update(dt);
	m_matchmakingManager.update(dt);

	// Debug
	if (ImGui::Begin("Group Manager")) {
		if (ImGui::Button("Create Group")) {
			createGroupLobby();
		}
		if (ImGui::Button("Leave Group")) {
			leaveGroupLobby();
		}
		if (ImGui::Button("Invite to group")) {
			inviteToGroupLobby();
		}
		if (ImGui::Button("Group Join Lobby")) {
			if (m_lobbyGroup->isInLobby() && getActive().isInLobby()) {
				m_lobbyGroup->command_joinMatchLobby(getActive().getLobbyId());
			}
		}
		if (ImGui::Button("Group Leave Lobby")) {
			if (m_lobbyGroup->isInLobby()) {
				m_lobbyGroup->command_joinMatchLobby(getActive().getLobbyId());
			}
		}
		m_lobbyGroup->imgui_properties();
		// Handle friend invites
		if (ImGui::TreeNode("Friends playing game")) {
			const EFriendFlags friendFlags = EFriendFlags::k_EFriendFlagImmediate;
			const int friendCount = SteamFriends()->GetFriendCount(friendFlags);
			for (size_t iFriend = 0; iFriend < friendCount; iFriend++)
			{
				const CSteamID steamIdForFriend = SteamFriends()->GetFriendByIndex(iFriend, friendFlags);
				FriendGameInfo_t gameInfo;
				SteamFriends()->GetFriendGamePlayed(steamIdForFriend, &gameInfo);
				const bool isPlayingSameGame = (gameInfo.m_gameID == CGameID(SteamUtils()->GetAppID())); // Check if friend is playing the same game
				if (isPlayingSameGame) {
					const std::string name = SteamFriends()->GetFriendPersonaName(steamIdForFriend);
					if (ImGui::Button(name.c_str())) {
						this->inviteToGroupLobby(steamIdForFriend);
					}
				}
			}
			ImGui::TreePop();
		}
	}
	ImGui::End();
}

bool LobbyManager::isReadyToDisplayLobby() const
{
	if (getType() == LobbyMatchType::Online) {
		if (m_lobbyGroup->isInLobby()) {
			// 
		}
		else {
			return this->isConnectedToLobby();
		}
	}
	else {
		return this->isConnectedToLobby();
	}
}

void LobbyManager::setAutoRequeue(bool autoRequeue)
{
	m_matchmakingManager.setAutoRequeue(autoRequeue);
}

bool LobbyManager::getAutoRequeue() const
{
	return m_matchmakingManager.getAutoRequeue();
}

void LobbyManager::setFilterSettings(const MatchmakingFilterSettings& filter)
{
	m_matchmakingManager.setFilterSettings(filter);
}

void LobbyManager::startMatchmaking()
{
	this->handleNonGroupHostExecutiveCall();

	m_matchmakingManager.startMatchmaking();
}

void LobbyManager::stopMatchmaking()
{
	m_matchmakingManager.stopMatchmaking();
}

MatchmakingState LobbyManager::getMatchmakingState() const
{
	return m_matchmakingManager.getState();
}

std::string LobbyManager::getMatchmakingFeedback() const
{
	return m_matchmakingManager.getMatchmakingFeedback();
}

float LobbyManager::getMatchmakingDuration() const
{
	return m_matchmakingManager.getMatchmakingDuration();
}

LobbyManager::LobbyManager() : m_matchmakingManager(this)
{
	for (size_t i = 0; i < m_lobbyTypes.size(); i++) {
		switch ((LobbyMatchType)i)
		{
		case LobbyMatchType::Sandbox:
			m_lobbyTypes[i] = std::make_unique<Lobby_Sandbox>();
			break;
		case LobbyMatchType::Online:
			m_lobbyTypes[i] = std::make_unique<Lobby_Online>();
			m_lobbyOnline = static_cast<Lobby_Online*>(m_lobbyTypes[i].get());
			break;
		default:
			m_lobbyTypes[i] = std::make_unique<Lobby_None>();
			break;
		}
	}
	m_lobbyGroup = std::make_unique<Lobby_Group>();
}