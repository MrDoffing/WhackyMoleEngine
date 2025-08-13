#pragma once

class I_LobbyCallback {
private:
	// Result of our request to create a Lobby.
	virtual void OnLobbyCreated(LobbyCreated_t* pCallback, bool bIOFailure) = 0;
	CCallResult< I_LobbyCallback, LobbyCreated_t > m_LobbyCreatedCallResult;

public:
	// Recieved upon attempting to enter a lobby
	virtual void OnLobbyEnter(LobbyEnter_t* pCallback) = 0;
	// Chat message for this lobby has been received. Use GetLobbyChatEntry to retrieve the contents.
	virtual void OnLobbyChatMsg(LobbyChatMsg_t* pCallback) = 0;
	// A lobby chat room state has changed, this is usually sent when a user has joined or left the lobby.
	virtual void OnLobbyChatUpdate(LobbyChatUpdate_t* pCallback) = 0;
	// The lobby metadata has changed. May be user data or lobby data that has changed.
	virtual void OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback) = 0;
	// Received when info of friend changes.
	virtual void OnPersonaStateChange(PersonaStateChange_t* pCallback) = 0;

public:
	I_LobbyCallback() = default;
	virtual ~I_LobbyCallback() = default;

	void connectCallback_LobbyCreated(SteamAPICall_t call) { m_LobbyCreatedCallResult.Set(call, this, &I_LobbyCallback::OnLobbyCreated); }
};