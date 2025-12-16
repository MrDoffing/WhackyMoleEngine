#include "pch.h"
#include "LobbyManager.h"
#include "GameplayEvents.h" 
#include "UIEvents.h" 
#include "Localization.h"

#include "Lobby_None.h"
#include "Lobby_Sandbox.h"
#include "Lobby_Online.h"
#include "Lobby_Group.h"
#include "Lobby_Tutorial.h"
#include "Lobby_ChallengeMode.h"

#include <isteamutils.h>

I_LobbyMatch& LobbyManager::getActive() const
{
	return *m_lobbyTypes[(int)m_type];
}

bool LobbyManager::canSendInvite() const
{
	if (!m_inviteCooldown)
		return true;
	return m_inviteCooldown->isFull();
}

void LobbyManager::OnGameLobbyJoinRequest(GameLobbyJoinRequested_t* pCallback) {
	if (SteamMatchmaking()->RequestLobbyData(pCallback->m_steamIDLobby)) // Request lobby data to determine lobby type
		m_lobbyJoinRequestId = pCallback->m_steamIDLobby; // Store the lobby ID for later use
}

void LobbyManager::OnLobbyEnter(LobbyEnter_t* pCallback)
{
	switch (pCallback->m_EChatRoomEnterResponse)
	{
	case EChatRoomEnterResponse::k_EChatRoomEnterResponseSuccess: {
		const CLobbyID lobbyId = pCallback->m_ulSteamIDLobby;
		I_LobbyCallback* pLobby = nullptr;
		if (lobbyId == m_lobbyGroup->getLobbyId()) { // use group lobby
			pLobby = m_lobbyGroup.get();
		}
		else if (lobbyId == m_lobbyTypes[(int)LobbyMatchType::Online]->getLobbyId()) { // use match lobby
			pLobby = m_lobbyOnline;
		}
		else { // lobby with matching id not found, use meta data 'lobbyType' to determine if group or match.
			const DataDictionary lobbyDataDictionary = ExtractLobbyData(lobbyId);
			LobbyType lobbyType = (LobbyType)lobbyDataDictionary.getValueFromKey_asInt("lobbyType", -1);
			if ((int)lobbyType == -1)
			{
				ErrorLogger::logWarning("Received OnLobbyEnter with invalid lobby type. LobbyId: " + std::to_string(lobbyId.ConvertToUint64()));
			}
			else {
				switch (lobbyType)
				{
				case LobbyType::Group: {
					pLobby = m_lobbyGroup.get();
				} break;
				case LobbyType::Match: {
					pLobby = m_lobbyOnline;
				} break;
				default:
					break;
				}
			}
		}
		// Handle event
		if (pLobby)
			pLobby->OnLobbyEnter(pCallback);
		else {
			// Something went wrong
			this->leaveMatchLobby(); // Leave lobby if we cannot enter it
		}
	} break;
	default:
		ErrorLogger::logWarning("Failed entering lobby: " + std::to_string(pCallback->m_ulSteamIDLobby) + " with response: " + std::to_string(pCallback->m_EChatRoomEnterResponse));
		this->leaveMatchLobby(); // Leave lobby if we cannot enter it
		break;
	}
}

void LobbyManager::OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback)
{
	const CLobbyID lobbyId = pCallback->m_ulSteamIDLobby;
	if (m_lobbyJoinRequestId == lobbyId) {
		m_lobbyJoinRequestId = k_steamIDNil; // reset lobby request id
		// handle join request
		const DataDictionary lobbyDataDictionary = ExtractLobbyData(lobbyId);
		LobbyType lobbyType = (LobbyType)lobbyDataDictionary.getValueFromKey_asInt("lobbyType", -1);
		if ((int)lobbyType == -1)
		{
			ErrorLogger::logWarning("Received GameLobbyJoinRequest with invalid lobby type. LobbyId: " + std::to_string(lobbyId.ConvertToUint64()));
			return;
		}

		switch (lobbyType)
		{
		case LobbyType::Group: {
			if (getActive().getLobbyState() != LobbyState::InGame) {
				if (m_lobbyGroup->isInLobby()) {
					// If we are already in a group lobby, leave and join new one
					m_lobbyGroup->leaveLobby();
				}
				// Handle the group lobby join request
				m_lobbyGroup->joinLobby(lobbyId);
			}
			else {
				ErrorLogger::logWarning("Not allowed to change lobby when in match. Ignoring lobby join request!");
				NotificationEvent ev;
				ev.type = NotificationEvent::Info;
				ev.title = Localization::getWString(L"ui.notifications.title_prohibited_join_request_to_group");
				ev.message = Localization::getWString(L"ui.notifications.msg_prohibited_join_request_to_group");
				ev.dispatch();
			}
		} break;
		case LobbyType::Match: {
			if (getType() == LobbyMatchType::Online) {
				// If we are already in a match lobby, leave and join new one
				leaveMatchLobby();
			}
			// Handle the match lobby join request
			joinMatchLobby(lobbyId);
		} break;
		default:
			break;
		}
	}
	else {
		I_LobbyCallback* pLobby = getLobbyCallback(lobbyId);
		if (pLobby)
			pLobby->OnLobbyDataUpdate(pCallback);
	}
}

void LobbyManager::OnPersonaStateChange(PersonaStateChange_t* pCallback)
{
	CSteamID steamId(pCallback->m_ulSteamID);
	ErrorLogger::log("Persona state update received. SteamID: " + std::to_string(pCallback->m_ulSteamID) + " (" + SteamFriends()->GetFriendPersonaName(steamId) + ")");
	int flags = pCallback->m_nChangeFlags;
	EPersonaChange flagBit = EPersonaChange::k_EPersonaChangeName;
	if (flags & flagBit) {
		flags -= flagBit;
		const std::string personaName = SteamFriends()->GetFriendPersonaName(steamId);
		ErrorLogger::log(" - ChangeName: Received Persona Name (" + personaName + ") for steamId: " + std::to_string(steamId.ConvertToUint64()));
	}
	flagBit = EPersonaChange::k_EPersonaChangeStatus;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - ChangeStatus");
	}
	flagBit = EPersonaChange::k_EPersonaChangeComeOnline;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - ComeOnline");
	}
	flagBit = EPersonaChange::k_EPersonaChangeGoneOffline;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - GoneOffline");
	}
	flagBit = EPersonaChange::k_EPersonaChangeGamePlayed;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - GamePlayed");
	}
	flagBit = EPersonaChange::k_EPersonaChangeGameServer;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - GameServer");
	}
	flagBit = EPersonaChange::k_EPersonaChangeAvatar;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - Avatar");
	}
	flagBit = EPersonaChange::k_EPersonaChangeJoinedSource;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - JoinedSource");
	}
	flagBit = EPersonaChange::k_EPersonaChangeLeftSource;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - LeftSource");
	}
	flagBit = EPersonaChange::k_EPersonaChangeRelationshipChanged;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - RelationshipChanged");
	}
	flagBit = EPersonaChange::k_EPersonaChangeNameFirstSet;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - FirstSet");
	}
	//if (flags & EPersonaChange::k_EPersonaChangeFacebookInfo) { // not available

	//}
	flagBit = EPersonaChange::k_EPersonaChangeNickname;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - Nickname");
	}
	flagBit = EPersonaChange::k_EPersonaChangeSteamLevel;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - SteamLevel");
	}
	flagBit = EPersonaChange::k_EPersonaChangeRichPresence;
	if (flags & flagBit) {
		flags -= flagBit;
		ErrorLogger::log(" - RichPresence");
	}
	if (flags) {
		ErrorLogger::log("Unhandled persona change flags: " + std::to_string(flags));
	}
	// Forward message to steam lobbies
	if (m_lobbyOnline)
		m_lobbyOnline->OnPersonaStateChange(pCallback);
	if (m_lobbyGroup) {
		I_LobbyCallback* groupLobbyCallback = static_cast<I_LobbyCallback*>(m_lobbyGroup.get());
		groupLobbyCallback->OnPersonaStateChange(pCallback);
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
		ErrorLogger::log("Non-host member made executive call. Leaving group!");

		NotificationEvent ev;
		ev.type = NotificationEvent::Info;
		ev.title = Localization::getWString(L"ui.notifications.title_prohibited_group_action");
		ev.message = Localization::getWString(L"ui.notifications.msg_prohibited_group_action");
		ev.dispatch();

		this->leaveGroupLobby();
	}
}

void LobbyManager::handleProhibitedGroupExecutiveCall()
{
	// Handle group member integrity
	if (m_lobbyGroup->isInLobby()) {
		// Not allowed as non-host member to make matchmaking calls.
		ErrorLogger::log("Member made prohibited call. Leaving group!");

		NotificationEvent ev;
		ev.type = NotificationEvent::Info;
		ev.title = Localization::getWString(L"ui.notifications.title_prohibited_group_action");
		ev.message = Localization::getWString(L"ui.notifications.msg_prohibited_group_action");
		ev.dispatch();

		this->leaveGroupLobby();
	}
}

bool LobbyManager::isConnectedToMatchLobby() const
{
	return getActive().isInLobby();
}

LobbyStatus LobbyManager::getMatchLobbyStatus() const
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

void LobbyManager::joinMatchLobby(CLobbyID id, bool ignoreGroupLogic)
{
	if (m_type != LobbyMatchType::None) {
		const bool ignoreGroupLogic = true;
		this->leaveMatchLobby(ignoreGroupLogic); // leave if already in lobby
	}

	if (!ignoreGroupLogic)
		this->handleNonGroupHostExecutiveCall();

	m_type = LobbyMatchType::Online;
	getActive().joinLobby(id);
}

void LobbyManager::leaveMatchLobby(bool ignoreGroupLogic)
{
	if (!ignoreGroupLogic)
		this->handleNonGroupHostExecutiveCall();

	getActive().leaveLobby();

	m_type = LobbyMatchType::None;
}

void LobbyManager::createMatchLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	if (m_type != LobbyMatchType::None) {
		const bool ignoreGroupLogic = true;
		this->leaveMatchLobby(ignoreGroupLogic); // leave if already in lobby
	}

	this->handleNonGroupHostExecutiveCall();

	m_type = LobbyMatchType::Online;
	getActive().createLobby(lobbyCreationInfo);
}

void LobbyManager::createLobby_Sandbox()
{
	if (m_type != LobbyMatchType::None) {
		const bool ignoreGroupLogic = true;
		this->leaveMatchLobby(ignoreGroupLogic); // leave if already in lobby
	}

	this->handleProhibitedGroupExecutiveCall();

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
	{
		if (!m_inviteCooldown || m_inviteCooldown->tryConsume())
		{
			SteamFriends()->ActivateGameOverlayInviteDialog(getActive().getLobbyId());
		}
	}
}

void LobbyManager::inviteToMatchLobby(CSteamID steamIdInvitee)
{
	const bool validLobby = getActive().isInLobby() && getActive().getLobbyId().IsLobby() && getActive().getLobbyId().IsValid();
	if (SteamMatchmaking() && validLobby)
	{
		if (!m_inviteCooldown || m_inviteCooldown->tryConsume())
		{
			SteamMatchmaking()->InviteUserToLobby(getActive().getLobbyId(), steamIdInvitee);
		}
	}
	else
		ErrorLogger::logWarning("Cannot invite friend to match lobby, not in a match lobby.");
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
	{
		if (!m_inviteCooldown || m_inviteCooldown->tryConsume())
		{
			SteamFriends()->ActivateGameOverlayInviteDialog(m_lobbyGroup->getLobbyId());
		}
	}
}

void LobbyManager::inviteToGroupLobby(CSteamID steamIdInvitee)
{
	if (SteamMatchmaking() && m_lobbyGroup->isInLobby())
	{
		if (!m_inviteCooldown || m_inviteCooldown->tryConsume())
		{
			SteamMatchmaking()->InviteUserToLobby(m_lobbyGroup->getLobbyId(), steamIdInvitee);
		}
	}
	else
		ErrorLogger::logWarning("Cannot invite friend to group lobby, not in a group lobby.");
}

LobbyGroupInfo LobbyManager::getGroupInfo() const
{
	return m_lobbyGroup->getGroupInfo();
}

void LobbyManager::createLobby_Tutorial()
{
	if (m_type != LobbyMatchType::None)
		this->leaveMatchLobby(); // leave if already in lobby

	this->handleProhibitedGroupExecutiveCall();

	LobbyCreationInfo lobbyCreationInfo;
	lobbyCreationInfo.gamemode = GameModeType::FFA8P;
	lobbyCreationInfo.isCustom = false;
	lobbyCreationInfo.isPrivate = true;
	lobbyCreationInfo.name = L"Tutorial";

	m_type = LobbyMatchType::Tutorial;
	getActive().createLobby(lobbyCreationInfo);
}

void LobbyManager::createLobby_ChallengeMode()
{
	if (m_type != LobbyMatchType::None)
		this->leaveMatchLobby(); // leave if already in lobby

	this->handleProhibitedGroupExecutiveCall();

	LobbyCreationInfo lobbyCreationInfo;
	lobbyCreationInfo.gamemode = GameModeType::FFA8P;
	lobbyCreationInfo.isCustom = false;
	lobbyCreationInfo.isPrivate = true;
	lobbyCreationInfo.name = L"Challenge Mode";

	m_type = LobbyMatchType::ChallengeMode;
	getActive().createLobby(lobbyCreationInfo);
}

void LobbyManager::update(float dt)
{
	getActive().update(dt);
	if (m_inviteCooldown)
		m_inviteCooldown->update();
	if (getActive().getStatus() == LobbyStatus::Broken)
		this->leaveMatchLobby(); // Note: Will also leave group lobby if in one.

	m_lobbyGroup->update(dt);
	m_matchmakingManager.update(dt);

	// Handle Group
	if (m_lobbyGroup->getStatus() == LobbyStatus::Broken)
		this->leaveGroupLobby();
	if (m_lobbyGroup->isInLobby()) {
		if (m_lobbyGroup->isLobbyOwner()) {
			// Handle syncing of matchLobbyId
			m_lobbyGroup->setMatchLobbyId(getActive().isInLobby() ? getActive().getLobbyId() : k_steamIDNil); // sync lobbyId to members
			// Handle syncing of group state
			if (m_matchmakingManager.getState() != MatchmakingState::Idle) {
				if (m_matchmakingManager.getState() == MatchmakingState::WaitingForMatch) {
					m_lobbyGroup->setGroupState(GroupState::InMatchLobby);
				}
				else {
					m_lobbyGroup->setGroupState(GroupState::Matchmaking);
				}
			}
			else if (getActive().isInLobby()) {
				m_lobbyGroup->setGroupState(GroupState::InMatchLobby);
			}
			else {
				m_lobbyGroup->setGroupState(GroupState::Idle);
			}
		}
		else { // if non-host member
			// sync members to align with lobby owner
			const bool isExpectedToBeInLobby = (m_lobbyGroup->getMatchLobbyId() != k_steamIDNil);
			if (isExpectedToBeInLobby) {
				// Member is expected to be in lobby so attempt to join the group owners lobby.
				const CLobbyID matchLobbyId = m_lobbyGroup->getMatchLobbyId();
				bool followGroupHost = false;
				if (m_type == LobbyMatchType::None)
					followGroupHost = true; // connect to owner if not in any lobby
				else {
					I_LobbyMatch& lobbyMatch = getActive();
					switch (lobbyMatch.getStatus())
					{
					case LobbyStatus::Broken:
						followGroupHost = false; // do nothing with broken match lobby
						break;
					case LobbyStatus::Healthy:
						followGroupHost = (lobbyMatch.getLobbyId() != matchLobbyId); // connect if not in same lobby
						break;
					case LobbyStatus::Inactive: // passthrough
					case LobbyStatus::Partial:
						followGroupHost = false; // is still connecting so wait
						break;
					default:
						followGroupHost = false;
						break;
					}
				}
				if (followGroupHost) {
					// connect to owner
					ErrorLogger::log("Following group host. Joining group host's match lobby: " + std::to_string(matchLobbyId.ConvertToUint64()));
					const bool ignoreGroupLogic = true;
					this->joinMatchLobby(matchLobbyId, ignoreGroupLogic);
					// Note: in case player is idling in PostMatchScoreState, we will leave the scoreboard state and enter the match lobby.
					ForceLeaveScoreboardStateEvent ev;
					ev.dispatch();
				}
			}
			else {
				// Member is not expected to be in lobby, so leave the lobby if in one.
				if (getActive().isInLobby()) {
					ErrorLogger::log("Following group host. Leaving match lobby.");
					const bool ignoreGroupLogic = true;
					this->leaveMatchLobby(ignoreGroupLogic);
				}
			}
		}
	}
}

void LobbyManager::imGuiProperties()
{
	if (ImGui::Button("Create Group")) {
		createGroupLobby();
	}
	if (ImGui::Button("Leave Group")) {
		leaveGroupLobby();
	}
	if (ImGui::Button("Invite to group")) {
		inviteToGroupLobby();
	}
	if (ImGui::TreeNode("Lobby Group")) {
		m_lobbyGroup->imgui_properties();
		ImGui::TreePop();
	}
	if (ImGui::TreeNode("Lobby Match")) {
		I_LobbyMatchCom& lobbyCom = getLobby();
		ImGui::Text("Name: %s", lobbyCom.getLobbyName().c_str());
		ImGui::Text("State: %s", LobbyStateAsString(lobbyCom.getLobbyState()).c_str());
		if (ImGui::TreeNode("Members")) {
			const std::vector<LobbyPlayerInfo>& players = lobbyCom.getLobbyPlayers();
			for (const auto& player : players)
			{
				const bool isOwner = (player.m_steamId == lobbyCom.getLobbyOwner());
				ImGui::Text("%s %s", player.m_name.c_str(), isOwner ? "(owner)" : "");
			}
			ImGui::TreePop();
		}
		ImGui::TreePop();
	}
	// Handle friend invites
	if (ImGui::TreeNode("Friends playing game")) {
		const EFriendFlags friendFlags = EFriendFlags::k_EFriendFlagImmediate;
		const int friendCount = SteamFriends()->GetFriendCount(friendFlags);
		for (int iFriend = 0; iFriend < friendCount; iFriend++)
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

bool LobbyManager::isReadyToDisplayLobby() const
{
	if (m_matchmakingManager.getState() != MatchmakingState::Idle) {
		return this->isConnectedToMatchLobby() && m_matchmakingManager.getState() == MatchmakingState::WaitingForMatch;
	}
	else if (m_lobbyGroup->isInLobby()) {
		return this->isConnectedToMatchLobby() && m_lobbyGroup->getGroupState() == GroupState::InMatchLobby;
	}
	else if (m_type == LobbyMatchType::Tutorial) {
		return false; // skip lobby for tutorial
	}
	else {
		return this->isConnectedToMatchLobby();
	}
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

std::wstring LobbyManager::getMatchmakingFeedback() const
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
		case LobbyMatchType::Tutorial:
			m_lobbyTypes[i] = std::make_unique<Lobby_Tutorial>();
			break;
		case LobbyMatchType::ChallengeMode:
			m_lobbyTypes[i] = std::make_unique<Lobby_ChallengeMode>();
			break;
		default:
			m_lobbyTypes[i] = std::make_unique<Lobby_None>();
			break;
		}
	}
	m_lobbyGroup = std::make_unique<Lobby_Group>();
	m_inviteCooldown = std::make_unique<CooldownTimer>(m_inviteCooldownDurationSeconds);
}