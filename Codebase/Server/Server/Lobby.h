#pragma once
#include "Game.h"
#include "Timer.h"
#include "NetworkUtility.h"

class Lobby
{

	/*
	Stores connected clients and performs a ready check before stating the game.
	*/


private:
	std::string m_nameList[8] = {
		"Peter",
		"Jocke",
		"Macke",
		"Erik",
		"David",
		"Martin",
		"Stefan",
		"Betty"
	};

	float3 m_colorList[8] = {
		float3(.91f,.23f,.23f),	//red = rgb(91%,23.1%,23.1%)
		float3(.57f,.86f,.41f),	//green = rgb(56.9%,85.9%,41.2%)
		float3(.10f,.69f,.61f),	//cyan = rgb(5.5%,68.6%,60.8%)
		float3(.97f,.76f,.17f),	//yellow = rgb(97.6%,76.1%,16.9%)
		float3(.98f,.42f,.11f),	//orange = rgb(98.4%,42%,11.4%)
		float3(.93f,.50f,.60f),	//pink = rgb(92.9%,50.2%,60%)
		float3(.66f,.52f,.95f),	//purple = rgb(65.9%,51.8%,95.3%)
		float3(.56f,.83f,.99f)	//blue = rgb(56.1%,82.7%,100%)
	};

	struct Spectator
	{
		std::shared_ptr<sf::TcpSocket> m_socket;
		int m_clientId;
		sf::IpAddress m_ip;
		unsigned short m_port;
	};

	//Are we in-game or waiting in lobby?
	bool m_inLobby = true;
	bool m_inGame = false;

	//List of connected clients. List shared with game class.
	std::shared_ptr<std::vector<std::shared_ptr<Player>>> m_lobbyPlayers;
	std::shared_ptr<std::vector<std::shared_ptr<Spectator>>> m_spectators;

	//The game instace that this lobby handles.
	std::shared_ptr<Game> m_game;

	//Packets that are used for client-server communication.
	std::deque<ClientToServer::CSM> m_packets;

	//UDP socket for sending snapshots
	std::shared_ptr<sf::UdpSocket> m_udpSocket;

	//unique id
	int m_id;

	//Fun name
	std::string m_lobbyName;

	//Randomly generated seed for further random generation
	//uint32_t m_seed = rand() /*% (UINT32_MAX)*/;
	NetShared::LobbySettings m_lobbySettings;
	NetShared::LobbySettings m_oldLobbySettings;
	uint8_t m_oldNumberOfPlayers = 0;

	//List of chat messages sent, move to game?
	std::list<std::string> m_chatMessages;

	//Ping check counter
	int m_pingCounter = 0;

	//Timer
	Timer m_timer;
	double m_nextTick = 0.0;
	double m_ticktime;

	

	//Mutex for pushing back messages
	std::mutex m_receiverMutex;

	//Handle packages
	void handlePackages();

	//Update game logic
	void updateGameLogic();

	//Send the snapshot
	void sendSnapShot();

	//Attempt to start the game if all players are ready
	void attemptStartGame();
	std::vector<NetShared::Explosion> m_explosionQueue;
	std::vector<NetShared::Explosion> m_explosionHistory;
	std::vector<NetShared::MineralDamage> m_mineralEventQueue;
	std::vector<NetShared::MineralDamage> m_mineralEventHistory;
	std::vector<int> m_playerDigAnimations;

	std::vector<NetShared::PlayerDrop> m_dropQueue;

public:
	//Constructor
	Lobby(std::string name, int id, std::shared_ptr<sf::UdpSocket> udpSocket);
	//Destructor
	~Lobby();

	//Handlers
	bool initializeGame();
	bool restartGame();
	bool clearPlayerList();

	//List modifications
	bool addPlayer(std::shared_ptr<sf::TcpSocket> socket, std::string name, int id);
	bool addSpectator(std::shared_ptr<sf::TcpSocket> socket, int id);
	bool removePlayer(std::shared_ptr<sf::TcpSocket> socket);
	bool removePlayer(int idToRemove);
	bool removeSpectator(int idToRemove);

	

	//Get-Set Functions
	std::shared_ptr<Player> getPlayer(std::shared_ptr<sf::TcpSocket>) const;
	std::shared_ptr<Player> getPlayer(int id) const;
	std::shared_ptr<Spectator> getSpectator(int id) const;
	NetShared::LobbySettings getLobbySettings() const;
	int getID() const;
	uint32_t getSeed() const;
	int getNrOfPlayers() const;
	bool inLobby() const;

	//Networking
	void receiveMessages(); //Handled on server side

	void endGame();

	//Push packet to lobby queue
	void pushBackPacket(ClientToServer::CSM);

	//Ping
	void sendPing();
	void receivePing(int clientId);

	//Check if the lobby is joinable;
	bool joinable();

	//One lobby tick
	void run();
};
