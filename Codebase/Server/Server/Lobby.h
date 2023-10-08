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

	/* Lobby Information */
	Timer m_timer_empty; // handles how long lobby has been empty
	bool m_isPrivate;
	bool m_inLobby = true;
	bool m_inGame = false;
	LobbyState m_state = LobbyState::InLobby;
	int m_id; //unique lobbyId
	std::wstring m_lobbyName;

	/* Players and Spectators */
	std::shared_ptr<std::mutex> m_playerMutex;
	
	std::shared_ptr<std::mutex> m_spectatorMutex;
	std::shared_ptr<std::vector<std::shared_ptr<Spectator>>> m_spectators;

	std::vector<std::shared_ptr<ClientGroup>> m_groups;

	/* Game Data */
	std::vector<NetShared::Explosion> m_explosionHistory;
	std::vector<NetShared::MineralDamage> m_mineralEventQueue;
	std::vector<NetShared::MineralDamage> m_mineralEventHistory;
	std::vector<int> m_playerDigAnimations;

	//std::mutex m_mineralShardsMutex;

	//Packets that are used for client-server communication.
	//std::deque<ClientToServer::CSM> m_packets;

	/* Lobby Settings */
	NetShared::LobbySettings m_lobbySettings;
	NetShared::LobbySettings m_oldLobbySettings;
	size_t m_oldNumberOfClients = 0;

	//List of chat messages sent
	std::list<std::string> m_chatMessages;

	//Ping check counter
	int m_pingCounter = 0;

	//PowerupTimer
	Timer m_powerupTimer;
	int m_powerupCounter = 0;

	/* Timer used for server tickrate */
	Timer m_timer;
	double m_ticktime;

	//Mutex for pushing back messages
	std::mutex m_receiverMutex;

	//Handle packages
	//void handlePackages();

	//Update game logic
	void updateGameLogic();

	//Send the snapshot
	//void sendTcpPackage();
	void sendDataToPlayers();

	//Attempt to start the game if all players are ready
	void attemptStartGame();

	void addPlayer(std::shared_ptr<GameClientConnection> client);
	void addSpectator(std::shared_ptr<GameClientConnection> client);
	bool removePlayer(ClientId idToRemove);
	bool removeSpectator(ClientId idToRemove);

public:
	//The game instace that this lobby handles.
	std::shared_ptr<Game> m_game;
	std::shared_ptr<std::vector<std::shared_ptr<Player>>> m_lobbyPlayers;

	//std::vector<NetShared::MineralDropData> m_mineralShards;
	std::vector<NetworkPowerup> m_powerUpEventQueue;
	std::vector<NetworkPowerupBox> m_powerUpBoxEventQueue;
	std::vector<NetworkDecor> m_decorDestructionEventQueue;
	//std::vector<NetShared::AnimationEvent> m_animationQueue;
	std::vector<NetShared::PlayerDrop> m_dropQueue;
	std::vector<NetShared::MineralDropData> m_mineralDrops;
	std::queue<ServerToClient::Killfeed> m_killfeedQueue;
	std::vector<NetShared::Explosion> m_explosionQueue;

	Lobby(std::wstring name, int playerCapacity, bool lockedSettings, bool teams, bool isPrivate, int id);
	~Lobby();

	//Handlers
	bool clearPlayerList();
	void endGame();

	void onMessage(const std::shared_ptr<ClientConnection>& clientConnection, DataStream receivedPacket);

	//List modifications
	//void addPlayer(std::shared_ptr<sf::TcpSocket> socket, std::string name, int id); //Deprecated
	bool connect(std::shared_ptr<GameClientConnection> client);
	bool connect(std::shared_ptr<ClientGroup> group);
	bool disconnect(std::shared_ptr<GameClientConnection> client);
	bool disconnect(std::shared_ptr<ClientGroup> group);
	void disconnectAll();
	//void disconnectPlayer(int id);
	//void disconnectSpectator(int id);

	//Get-Set Functions
	std::shared_ptr<Player> getPlayer(ClientId id) const;
	std::shared_ptr<Player> getPlayerByIndex(size_t index) const;
	std::shared_ptr<Spectator> getSpectator(ClientId id) const;
	std::shared_ptr<GameClientConnection> getClient(ClientId id) const;
	std::shared_ptr<ClientGroup> getGroup(GroupId gid);
	NetShared::LobbySettings getLobbySettings() const;
	int getID() const;
	uint32_t getSeed() const;
	size_t getNrOfPlayers() const;
	size_t getNrOfSpectators() const;
	std::wstring getName() const;
	const NetShared::LobbySettings& getSettings() const;
	bool isPrivate() const;
	double getTimeEmpty() const;

	//Push packet to lobby queue
	//void pushBackPacket(ClientToServer::CSM);

	//Ping
	void receivePing(int clientId);

	//Check if the lobby is joinable;
	bool joinable();
	bool isFull() const;
	bool inLobby() const;

	//One lobby tick
	void run();
};
