#pragma once
#include "I_Lobby.h"

enum class LobbyType {
	None,
	Sandbox,
	Online,
	LENGTH
};

class LobbyManager {
private:

	LobbyType m_type = LobbyType::None;
	std::array<std::unique_ptr<I_Lobby>, (int)LobbyType::LENGTH> m_lobbyTypes;

	I_Lobby& getActive() const;

	STEAM_CALLBACK(LobbyManager, OnGameLobbyJoinRequest, GameLobbyJoinRequested_t);

public:

	/*
	* Returns true if lobby is created and has been connected to.
	* If an online lobby, then it might take a sec for player to actually connect.
	*/
	bool isConnectedToLobby() const;
	LobbyStatus getLobbyStatus() const;
	LobbyType getType() const;
	/*
	* Returns lobby communication interface.
	* If type is None, it will return dummy interface.
	* Note: Might not be connected to lobby yet. Check with isConnectedToLobby().
	*/
	I_LobbyCom& getLobby() const;

	//Join lobby (online)
	void joinLobby(CLobbyID id);

	// Leave lobby (sandbox/online)
	void leaveLobby();

	// Create lobby (online)
	void createLobby(const LobbyCreationInfo& lobbyCreationInfo);
	// Create lobby (sandbox)
	void createLobby_Sandbox();

	void update(double dt);

	LobbyManager();
	~LobbyManager() = default;
};
