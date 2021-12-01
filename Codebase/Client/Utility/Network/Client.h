#pragma once
#include "Timer.h"
#include "NetworkUtility.h"
#include "Dynamite.h"
#include "MineralShard.h"

#define CLIENT_TICK_RATE 60.0

class Client {
public:
	//Struct that holds info about lobbies
	struct LobbyInfo
	{
		int lobbyID;
		int nrOfPlayers;
		bool inLobby;
	};

	//Enum for what the client is connecting to
	enum ConnectTo
	{
		Nothing,
		Server,
		Lobby
	};

	//Template function for sending whatever to server (As long as the operator is defined)
	template<typename T>
	sf::Socket::Status sendTCPData(ClientToServer::packageType type, T data)
	{
		sf::Packet packet;

		//Send header
		ClientToServer::Header header;
		header.clientId = m_clientId;
		header.lobbyId = m_lobbyId;
		packet << header;

		//Send lobbySettings
		packet << type;
		packet << data;

		return m_tcpSocket.send(packet);
	}

private:
	//Singleton
	static Client m_this;

	Client();
	~Client();

	// -- General networking variables -

	//TCP packet that is sent to the server
	sf::Packet m_tcpPacket;

	//Standard IP-address to Server
	sf::IpAddress m_serverIP = "79.138.39.73";

	//Thread that receives TCP-packets and pushes them to a queue
	std::thread* m_receivePacketThread = nullptr;
	bool m_runThread = false;

	//UDP socket that sends to the server
	sf::UdpSocket m_udpSocket;

	//Thread that receives TCP-packets and pushes them to a queue
	std::thread* m_udpReceiverThread = nullptr;
	bool m_runUdpThread = false;

	//Thingumajig that receives stuff from multiple sockets
	sf::SocketSelector m_selector;

	//Only one thread should work with network at any given time
	std::mutex m_workMutex;

	//Mutex for sending and recieving packets
	std::mutex m_udpSocketMutex;

	//Ping time
	double m_pingTime = 0.0;

	//Recieved packets
	std::deque<sf::Packet> m_receivedPackets;
	std::mutex m_receivedPacketsMutex;

	//chat window text
	std::string m_chatText;

	//Client tickrate variables
	Timer m_timer;
	double m_nextTick = 0.0;
	double m_ticktime;

	//Timer for UDP
	Timer m_udpTimer;

	// -- Game specific networking variables -- 
	
	//drop ID
	int m_dropCounter = 0;

	//Grappling hook data
	GrappleData m_grappleData;

	Timer m_highPingTimer;

	// -- General network functions --

	//Handle the incoming package
	void handlePackages();

	//Receive something from the server
	void receivePackage();
	void receivePackageForMultithreaded();
	void receiveUdpMessage();

	//Start receiving packages
	void startReceivingThread();

	//Collects and sends a struct of client information to the server with UDP
	void sendClientInfoToServer();

	//Attempt connection to the server
	bool attemptConnection();

	//Handle the status returned from a Receive/Send function call
	void handleStatus(sf::Socket::Status);

	// -- Game specific network functions --

	//Set readySet to all open slots
	void clearReadySet();

	//Reset score board
	void resetScoreBoard();

public:
	// - Singleton -
	static Client* getInstance();

	// -- General network functions --

	//Runs once every "gameloop"
	void update();

	//Work given to one thread
	void run();

	//Runs if we have passed a certain time threshold
	void tick();

	// -- Game specific network functions --

	//In-game events
	void addScore(int score);
	void startDigAnimation();
	void dealDamageToPlayer(int id, float dmg, int sourceID, NetShared::DamageType damageType);
	void dealDamageToMineral(int id, int dmg);
	void addHealth(float health);
	void depositMinerals(int nrOfMinerals);
	void createDrop(float3 pos, int score);
	void removeDrop(int id);
	void addExplosion(NetShared::Explosion exp);
	void respawn();

	//Atomic pushback of dynamites
	void addToClientDynamites(std::shared_ptr<Dynamite> d);

	//Automatic pushback of mineral drops
	void addToClientMineralDropStream(std::shared_ptr<MineralShard> m);

	//Grapple functions
	void startGrapple(bool state, float3 pos, float3 dir);
	void stopGrapple(bool state);

	void claimMineralDrop(int id, int score);

	// -- In-lobby functions --

	//Set this client's ready status
	void setReady(bool status);

	//Inform the server that we have loaded the map
	void doneLoadingMap();

	//Reset ready statuses
	void resetReadySet();

	//Counting down to start the match
	void updateCountDown(double);

	//Join a lobby
	void joinLobby(int id);
	void spectateLobby(int id);

	//Leave a lobby
	void leaveLobby();

	//Helper function for setting the variables in lobby settings
	void setLobbySettings(int gameTime,
		int pointsGoal,
		int mineralDensity,
		float mapsize,
		uint32_t seed,
		bool teams);

	// -- General network functions --

	//Clear tcp packet
	void clearTcpPacket();

	//Set the server IP
	void setServerIP(std::string ip);

	//Public network functions
	void handlePlayerData(std::vector<PlayerData> pd);

	//Reset player info, when getting disconnected and reconnecting
	void resetClientInfo();

	//Return true if the scoreBoard is empty
	bool isScoreBoardEmpty() const;

	void changecolor(float3 color);



	// -- -- Public variables -- --


	// -- General network variables --

	//TCP socket that sends to the server
	sf::TcpSocket m_tcpSocket;

	//Are we connected to a server?
	std::atomic_bool m_connected = false;

	//What are we connecting to: Server or Lobby?
	ConnectTo m_connectingTo = ConnectTo::Nothing;

	//Server name
	std::wstring m_serverName = L"Albin";

	//True if the network active
	bool m_networkActive = false;

	//Vector of lobbies currently on the server
	std::vector<LobbyInfo> m_lobbys;

	//True if sending on UDP as well
	bool m_useUdp = true;

	// -- Lobby variables --

	//Unique number between 0 and 7
	int m_placeInVector = 0;

	//Ready set in lobbies
	std::vector<ServerToClient::ReadySet> m_readySet;

	//Score board
	ServerToClient::ScoreBoardEntry m_scoreBoard[MAX_PLAYERS_LOBBY];

	//Lobby ID of occupied lobby
	int m_lobbyId = UINT8_MAX;

	//Settings for occupied lobby
	NetShared::LobbySettings m_lobbySettings;

	//Count down timer until match start
	double m_matchStartTimer = 0.0;

	//Score board (Needs namechange)
	std::vector<ServerToClient::ScoreBoardData> m_playerStats;

	//True map size is = lobbySettings.mapSize * nrOfPlayers
	float m_trueMapSize = 0;

	// -- Player info --
	//Client ID
	int m_clientId = NULL;

	//Player name
	std::string m_name;

	//Player colour
	float3 m_playerColor;

	//Points in inventory
	int m_playerScoreInventory = 0;

	//Points in bank
	int m_playerScoreBank = 0;

	//Player health
	float m_playerHealth = 100.0f;

	//Is the player dead
	bool m_dead = false;


	// -- Game state --

	//True if the game is over
	bool m_gameOver = false;

	//True if the match has started
	bool m_matchStarted = false;

	//True if the count down to start has started
	bool m_countDownStarted = false;

	//True if in match
	bool m_inMatch = false;


	// -- In-game variables --

	//Time Limit for current active game session
	float m_gameTimeLimit = 0.0f;

	//Used to help us know if we need to pop from play state if server dies.
	bool m_disconnected = false;

	std::shared_ptr<std::deque<NetShared::PlayerDrop>> m_dropEvents;
	std::shared_ptr<std::mutex> m_dropEventsMutex;


	std::shared_ptr<std::deque<NetworkPowerup>> m_powerupEvents;
	std::shared_ptr<std::mutex> m_powerupMutex;

	std::shared_ptr<std::deque<NetworkPowerupBox>> m_powerupBoxEvents;
	std::shared_ptr<std::mutex> m_powerupBoxMutex;

	//Vector of enemy players
	std::vector<Enemy> m_enemies;

	//Vector of positions of explosions
	std::vector<NetShared::Explosion> m_explosions;

	//Deque of animations to be played
	std::shared_ptr<std::deque<NetShared::AnimationEvent>> m_animationEvents;
	std::shared_ptr<std::mutex> m_animationMutex;

	//Vector with information about minerals that have taken damage
	std::vector<NetShared::MineralDamage> m_receivedMineralDamage;

	//Local bomb data
	std::vector<std::shared_ptr<Dynamite>> m_clientDynamites;
	std::shared_ptr<std::mutex> m_clientBombMutex;

	//Mineral drop data stream
	std::vector<std::shared_ptr<MineralShard>> m_clientMineralStream;
	std::shared_ptr<std::deque<NetShared::MineralDropData>> m_allMineralStream;
	std::shared_ptr<std::mutex> m_clientMineralDropMutex;
	std::shared_ptr<std::mutex> m_allMineralDropMutex;

	//Enemy bomb data
	std::shared_ptr<std::deque<NetShared::PlayerBomb>> m_bombDataStream;
	std::shared_ptr<std::mutex> m_enemyBombMutex;

	//True if client is a spectator
	bool m_spectator = false;

	//If the game has teams in it
	bool m_teams = false;
};