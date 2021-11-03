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

	std::string m_colorList[8] = {
		"912323",	//red = rgb(91%,23.1%,23.1%)
		"578641",	//green = rgb(56.9%,85.9%,41.2%)
		"569788",	//cyan = rgb(56.1%,97.3%,88.6%)
		"987233",	//yellow = rgb(98.4%,72.5%,32.9%)
		"964929",	//orange = rgb(96.1%,49%,29%)
		"935060",	//pink = rgb(92.9%,50.2%,60%)
		"665295",	//purple = rgb(65.9%,51.8%,95.3%)
		"306190"	//blue = rgb(30.2%,60.8%,90.2%)
	};

	//Are we in-game or waiting in lobby?
	bool m_inLobby = true;
	bool m_inGame = false;

	//List of connected clients. List shared with game class.
	std::shared_ptr<std::vector<std::shared_ptr<Player>>> m_lobbyPlayers;

	//The game instace that this lobby handles.
	std::shared_ptr<Game> m_game;

	//Packets that are used for client-server communication.
	std::deque<ClientToServerMessage> m_csms;

	//UDP socket for sending snapshots
	std::shared_ptr<sf::UdpSocket> m_udpSocket;

	//unique id
	int m_id;

	//Fun name
	std::string m_lobbyName;

	//Randomly generated seed for further random generation
	uint32_t m_seed = rand() /*% (UINT32_MAX)*/;

	//List of chat messages sent, move to game?
	std::list<ChatMessage> m_chatMessages;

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

	std::vector<ExplosionData> m_explosionQueue;
	std::vector<MineralDamageEvent> m_mineralEventQueue;

	std::vector<DropEvent> m_dropQueue;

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
	bool removePlayer(std::shared_ptr<sf::TcpSocket> socket);
	bool removePlayer(int idToRemove);

	//Get-Set Functions
	std::shared_ptr<Player> getPlayer(std::shared_ptr<sf::TcpSocket>) const;
	std::shared_ptr<Player> getPlayer(int id) const;
	int getID() const;
	uint32_t getSeed() const;
	size_t getNrOfPlayers() const;
	bool inLobby() const;

	//Networking
	void receiveMessages(); //Handled on server side

	void endGame();

	//Push packet to lobby queue
	void pushBackPacket(ClientToServerMessage csm);

	//Ping
	void sendPing();
	void receivePing(int clientId);

	//Check if the lobby is joinable;
	bool joinable();

	//One lobby tick
	void run();
};
