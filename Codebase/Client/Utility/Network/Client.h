#pragma once
#include "Timer.h"
#include "NetworkUtility.h"
#include "Dynamite.h"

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
	static Client m_this;

	sf::IpAddress m_serverIP = "79.138.39.73";

	bool m_networkActive = false;

	//Private stuff
	sf::TcpSocket m_tcpSocket;
	std::thread* m_receivePacketThread = nullptr;

	sf::UdpSocket m_udpSocket;
	std::thread* m_udpReceiverThread = nullptr;

	sf::SocketSelector m_selector;

	//Are we connected to a server?
	std::atomic_bool m_connected = false;

	//Only one thread should work with network at any given time
	std::mutex m_workMutex;

	//Mutex for reading bomb stream
	std::shared_ptr<std::mutex> m_enemyBombMutex;
	std::shared_ptr<std::mutex> m_clientBombMutex;

	//Mutex for sending and recieving packets
	std::mutex m_udpSocketMutex;

	//Client ID and name
	int m_clientId = NULL;
	std::string m_name;

	double m_pingTime = 0.0;
	double m_bombTimer = 0.0;
	double m_matchStartTimer = 0.0;

	bool m_gameOver = false;
	bool m_inMatch = false;
	bool m_postMatch = false;
	bool m_matchStarted = false;
	bool m_countDownStarted = false;
	bool m_bruteForceNetwork = false;

	//What lobby are we in?
	int m_lobbyId = UINT8_MAX;
	NetShared::LobbySettings m_lobbySettings;

	//Recieved packets
	std::deque<sf::Packet> m_receivedPackets;
	std::mutex m_receivedPacketsMutex;

	//chat window text
	std::string m_chatText;

	//Vector of lobbies currently on the server
	std::vector<LobbyInfo> m_lobbys;

	bool m_runThread = false;
	bool m_runUdpThread = false;

	//What are we connecting to
	ConnectTo m_connectingTo = ConnectTo::Nothing;

	//Handle the incoming package
	void handlePackages();

	//Receive something from the server
	void receivePackage();
	void receivePackageForMultithreaded();
	void receiveUdpMessage();

	//Start receiving packages
	void startReceivingThread();

	//Helper function for sending a CSM to the server
	//sf::Socket::Status sendClientToServer(ClientToServerMessage msg);

	//Collects and sends a struct of client information to the server with UDP
	void sendClientInfoToServer();

	//Attempt connection to the server
	bool attemptConnection();


	//Reset score board
	void resetScoreBoard();

	//Handle a set status, so we dont have to write the same code on 50 different places
	void handleStatus(sf::Socket::Status);

	std::string readNameFromFile();
	void saveNameToFile(std::string name);
	std::string m_filePath = "playerSettings.txt";

	Client();
	~Client();

	//std::vector<float3> m_positions;
	std::vector<ServerToClient::ScoreBoardData> m_playersInfoString;

	//Client tickrate variables
	Timer m_timer;
	double m_nextTick = 0.0;
	double m_ticktime;

	//Timer for UDP
	Timer m_udpTimer;
	bool m_useUdp = true;

	//Time Limit for current active game session
	float m_gameTimeLimit = -1.0f;

	//ClientToServerMessage m_csm;
	sf::Packet m_tcpPacket;

	std::vector<Enemy> m_enemies;
	std::vector<NetShared::Explosion> m_explosions;
	//std::vector<ExplosionData> m_explosionsToSend;
	//std::vector<DamageEvent> m_playerDamage;
	std::vector<ServerToClient::ReadySet> m_readySet;

	//std::vector<MineralDamageEvent> m_mineralDamage;
	std::vector<NetShared::MineralDamage> m_receivedMineralDamage;

	std::vector<std::shared_ptr<Dynamite>> m_clientDynamites;
	std::shared_ptr<std::deque<NetShared::PlayerBomb>> m_bombDataStream;

	std::shared_ptr<std::deque<NetShared::PlayerDrop>> m_dropEvents;

	ServerToClient::ScoreBoardEntry m_scoreBoard[MAX_PLAYERS_LOBBY]; //Static mohahaha no one can stop me now! Can cause crashes

	//Set readySet to all open slots
	void clearReadySet();

	float3 m_playerColor;
	float m_playerHealth = 100.0f;
	int m_playerScoreInventory = 0;
	int m_playerScoreBank = 0;
	//float m_gameTimeRemaining = 0;
	//bool m_depositToBank = false;
	int m_dropCounter = 0;

	GrappleData m_grappleData;

public:
	//Public stuff
	static Client* getInstance();

	void update();
	void run();
	void tick();

	void setServerIP(std::string ip);

	//Helper function for sending a command string to the server
	//void sendCommand(std::string s);

	//Imgui stuff
	void imguiProperties();
	void simpleImgui();

	void handlePlayerData(std::vector<PlayerData> pd);

	//Reset player info, when getting disconnected and reconnecting
	void resetClientInfo();
	bool getNetworkActive() const;
	void setNetworkActive(bool b);

	void dealDamageToPlayer(int id, float dmg);
	void dealDamageToMineral(int id, int dmg);
	void addScore(int score);

	void createDrop(float3 pos, int score);
	void removeDrop(int id);

	//void clearCSM();

	//Add an explosion that will be sent to the server in the next Tick
	void addExplosion(NetShared::Explosion exp);

	//Add a bomb that will be sent to the server in the next Tick
	//void addBomb(BombMovement bomb);

	void addToClientDynamites(std::shared_ptr<Dynamite> d);

	std::shared_ptr<std::mutex> getEnemyBombMutex();

	void setReady(bool status);

	void doneLoadingMap();

	//Reset ready statuses
	void resetReadySet();

	//Counting down to start the match
	void updateCountDown(double);

	//Join a lobby
	void joinLobby(int id);
	//Leave a lobby
	void leaveLobby();

	//Send generic data
	/*sf::Socket::Status sendTCPData(ClientToServer::packageType type, int data);
	sf::Socket::Status sendTCPData(ClientToServer::packageType type, float data);*/

	//Gets
	std::vector<Enemy>* getEnemies();
	std::vector<LobbyInfo>* getLobbies();
	uint32_t getSeed() const;
	uint8_t getLobbyId() const;
	bool isConnected() const;
	ConnectTo getConnectTo() const;
	bool getInMatch() const;
	void setConnectTo(const ConnectTo newConnection);
	std::vector<NetShared::Explosion>* getExplosionPositions();
	std::shared_ptr<std::deque<NetShared::PlayerBomb>> getEnemyBombData();
	std::vector<NetShared::MineralDamage>* getMineralEvents();
	int getId() const;
	std::string getName() const;
	std::shared_ptr<std::deque<NetShared::PlayerDrop>> getDropEvents() const;
	std::vector<ServerToClient::ScoreBoardData> getPlayerInfoString();

	void clearTcpPacket();

	float getMyHealth() const;
	void addHealth(float health);
	void depositMinerals(int nrOfMinerals);

	int getMyScoreInventory() const;
	int getMyScoreBank() const;
	float3 getMyColor() const;
	float getGameTimeRemaining() const;
	void setGameOver(bool);
	double getCountDownTimer() const;
	bool getCountDownStarted() const;
	bool getGameOver() const;
	bool getMatchStarted() const;
	bool getBruteForceNetwork() const;
	std::vector<ServerToClient::ReadySet>* getReadySet();
	ServerToClient::ScoreBoardEntry* getScoreBoard();
	bool isScoreBoardEmpty() const;

	void setLobbySettings(int gameTime,
		int pointsGoal,
		int mineralDensity,
		float mapsize,
		uint32_t seed);
	NetShared::LobbySettings getLobbySettings() const;

	bool getPostMatch() const;
	void setPostMatch(bool);

	bool isUsingUDP();

	void startDigAnimation();
	void startGrapple(bool state, float3 pos, float3 dir);
	void stopGrapple(bool state);

	//Public variables
	int m_placeInVector = 0;
};