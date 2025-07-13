#pragma once
#include "LobbyCommon.h"
#include "I_Lobby.h"
#include "I_LobbyCallback.h"

class Lobby_Group : public I_Lobby, public I_LobbyCallback
{
private:
	enum ChatMessageType {
		Command_JoinMatchLobby,
		Command_LeaveMatchLobby,
	};

	// Lobby name
	//std::string m_lobbyName;

	// List of members in the group lobby
	std::vector<CSteamID> m_members;

private:
	/* I_LobbyCallback Interface */
	void OnLobbyCreated(LobbyCreated_t* pCallback, bool bIOFailure) override;
	void OnLobbyEnter(LobbyEnter_t* pCallback) override;
	void OnLobbyChatMsg(LobbyChatMsg_t* pCallback) override;
	void OnLobbyChatUpdate(LobbyChatUpdate_t* pCallback) override;
	void OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback) override;

	void handleChatMessage(CSteamID steamIdSender, DataStream& message);

	void updateMembers();

public:

	void command_joinMatchLobby(CLobbyID lobbyId);
	void command_leaveMatchLobby();

	/* I_Lobby Interface */
	void createLobby(const LobbyCreationInfo& lobbyCreationInfo) override;
	void joinLobby(CLobbyID lobbyId) override;
	void leaveLobby() override;
	void update(double dt) override;
	void imgui_properties();
};