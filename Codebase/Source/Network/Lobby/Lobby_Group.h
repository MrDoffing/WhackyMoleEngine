#pragma once
#include "LobbyCommon.h"
#include "I_Lobby.h"
#include "I_LobbyCallback.h"

enum class GroupState {
	Idle,
	Matchmaking,
	InMatchLobby
};
static std::string GroupStateAsString(GroupState state) {
	switch (state) {
	case GroupState::Idle: return "Idle";
	case GroupState::Matchmaking: return "Matchmaking";
	case GroupState::InMatchLobby: return "InMatchLobby";
	default: return "Unknown";
	}
}

struct LobbyGroupInfo {
	bool isInGroup = false;
	std::vector<std::string> members;
	std::vector<CSteamID> steamId;
	GroupState m_groupState = GroupState::Idle;
};

class Lobby_Group : public I_Lobby, public I_LobbyCallback
{
private:

	// Lobby name
	//std::string m_lobbyName;

	// List of members in the group lobby
	struct MemberInfo {
		CSteamID steamId = k_steamIDNil;
		std::string name;
	};
	std::vector<MemberInfo> m_members;

	GroupState m_groupState = GroupState::Idle;
	CLobbyID m_matchLobbyId = k_steamIDNil;

private:
	/* I_LobbyCallback Interface */
	void OnLobbyCreated(LobbyCreated_t* pCallback, bool bIOFailure) override;
	void OnLobbyEnter(LobbyEnter_t* pCallback) override;
	void OnLobbyChatMsg(LobbyChatMsg_t* pCallback) override;
	void OnLobbyChatUpdate(LobbyChatUpdate_t* pCallback) override;
	void OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback) override;
	void OnPersonaStateChange(PersonaStateChange_t* pCallback) override;

	void handleChatMessage(CSteamID steamIdSender, DataStream& message); // UNUSED

	void updateMembers();

	void clear();

public:

	void setGroupState(GroupState state);
	GroupState getGroupState() const;
	void setMatchLobbyId(CLobbyID matchLobbyId);
	CLobbyID getMatchLobbyId() const;

	LobbyGroupInfo getGroupInfo() const;

	/* I_Lobby Interface */
	void createLobby(const LobbyCreationInfo& lobbyCreationInfo) override;
	void joinLobby(CLobbyID lobbyId) override;
	void leaveLobby() override;
	void update(float dt) override;
	void imgui_properties();
};