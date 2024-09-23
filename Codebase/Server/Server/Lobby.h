#pragma once
#include "Game.h"
#include "Timer.h"
#include "NetworkUtility.h"
#include "GameClientConnection.h"
#include "ClientGroup.h"

class Lobby
{
private:
	TeamColors m_teamColors;

	enum class LobbyState {
		InLobby,
		InGame
	};

	std::vector<std::string> createBotNameList();
	const std::vector<std::string> m_botNames = createBotNameList();

	/* Lobby Information */
	Timer m_timer_empty; // handles how long lobby has been empty
	bool m_isPrivate;
	bool m_inLobby = true;
	bool m_inGame = false;
	LobbyState m_state = LobbyState::InLobby;
	LobbyID m_lobbyId = LOBBY_ID_NULL; //unique lobbyId
	std::wstring m_lobbyName;

	/* Players and Spectators */
	std::shared_ptr<std::vector<std::shared_ptr<Spectator>>> m_spectators;

	std::vector<std::shared_ptr<ClientGroup>> m_groups;

	/* Game Data */
	std::vector<NetShared::MineralDamage> m_mineralEventQueue;
	std::vector<NetShared::MineralDamage> m_mineralEventHistory;
	std::vector<int> m_playerDigAnimations;

	/* Lobby Settings */
	NetShared::LobbySettings m_lobbySettings;
	NetShared::LobbySettings m_oldLobbySettings;
	size_t m_oldNumberOfClients = 0;

	//List of chat messages sent
	std::list<std::string> m_chatMessages;

	//PowerupTimer
	Timer m_powerupTimer;
	int m_powerupCounter = 0;

	/* Timer used for server tickrate */
	Timer m_timer;
	double m_ticktime;
	size_t m_tickCounter = 0;

	//Update game logic
	void updateGameLogic();

	//Send the snapshot
	void sendDataToPlayers();

	//Attempt to start the game if all players are ready
	void attemptStartGame();

	void addPlayer(std::shared_ptr<GameClientConnection> client);
	void addSpectator(std::shared_ptr<GameClientConnection> client);
	bool removePlayer(ClientID idToRemove);
	bool removeSpectator(ClientID idToRemove);

	// Network Methods
	void sendMessageToPlayers(DataStream& message, bool reliable = true);
	void sendMessageToSpectators(DataStream& message, bool reliable = true);
	void sendMessageToAll(DataStream& message, bool reliable = true);
	void sendBankInfo();

	void syncSpectatorData();
	void syncPlayerReadyData();

	void addBot();
	std::string getRandomBotName() const;

public:
	//The game instace that this lobby handles.
	std::shared_ptr<Game> m_game;
	std::shared_ptr<std::vector<std::shared_ptr<Player>>> m_lobbyPlayers;

	std::vector<NetworkPowerup> m_powerUpEventQueue;
	std::vector<NetworkPowerupBox> m_powerUpBoxEventQueue;
	std::vector<NetworkDecor> m_decorDestructionEventQueue;
	//std::vector<NetShared::AnimationEvent> m_animationQueue;
	std::vector<NetShared::PlayerDrop> m_dropQueue;
	std::queue<ServerToClient::Killfeed> m_killfeedQueue;

	Lobby(std::wstring name, int playerCapacity, bool lockedSettings, bool teams, bool isPrivate, LobbyID lobbyId);
	~Lobby();

	//Handlers
	bool clearPlayerList();
	void endGame();

	void onMessage(const std::shared_ptr<ClientConnection>& clientConnection, DataStream receivedPacket);

	//List modifications
	bool connect(std::shared_ptr<GameClientConnection> client);
	bool connect(std::shared_ptr<ClientGroup> group);
	bool disconnect(std::shared_ptr<GameClientConnection> client);
	bool disconnect(std::shared_ptr<ClientGroup> group);
	void disconnectAll();

	//Get-Set Functions
	std::shared_ptr<Player> getPlayer(ClientID id) const;
	std::shared_ptr<Player> getPlayerByIndex(size_t index) const;
	std::shared_ptr<Spectator> getSpectator(ClientID id) const;
	std::shared_ptr<GameClientConnection> getClient(ClientID id) const;
	std::shared_ptr<ClientGroup> getGroup(GroupID gid);
	NetShared::LobbySettings getLobbySettings() const;
	LobbyID getID() const;
	uint32_t getSeed() const;
	size_t getNrOfRealPlayers() const;
	size_t getNrOfPlayers() const;
	size_t getNrOfSpectators() const;
	std::wstring getName() const;
	const NetShared::LobbySettings& getSettings() const;
	bool isPrivate() const;
	double getTimeEmpty() const;

	//Ping
	void receivePing(ClientID clientId);

	//Check if the lobby is joinable;
	bool joinable();
	bool isFull() const;
	bool inLobby() const;

	//One lobby tick
	void run();
};
