#pragma once
#include "Timer.h"
#include "NetworkUtility.h"
#include "Dynamite.h"
#include "MineralShard.h"
#include "ServerConnection.h"

#define CLIENT_TICK_RATE 60.0

typedef DataStream ServerPacket;
typedef DataStream LobbyPacket;

class Client : ServerConnection {
public:

	//Enum for what the client is connecting to
	//enum ConnectTo
	//{
	//	Nothing,
	//	Server,
	//	Lobby
	//};

	//Template function for sending whatever to server (As long as the operator is defined)
	//template<typename T>
	//void sendTCPData(ClientToServer::packageType type, T data)
	//{
	//	m_tcpPacket << type;
	//	m_tcpPacket << data;
	//}

private:
	//Singleton
	static Client m_this;

	Client();
	~Client();

	// -- General networking variables -



	//Standard IP-address to Server
	//sf::IpAddress m_serverIP = "79.138.39.73";

	////Thread that receives TCP-packets and pushes them to a queue
	//std::thread* m_receivePacketThread = nullptr;
	//std::thread* m_senderPacketThread = nullptr;
	//bool m_runThread = false;

	////UDP socket that sends to the server
	//sf::UdpSocket m_udpSocket;

	//Thread that receives TCP-packets and pushes them to a queue
	//std::thread* m_udpReceiverThread = nullptr;
	//bool m_runUdpThread = false;

	//Thingumajig that receives stuff from multiple sockets
	//sf::SocketSelector m_selector;

	//Only one thread should work with network at any given time
	//std::mutex m_workMutex;

	//Mutex for sending and recieving packets
	//std::mutex m_udpSocketMutex;

	//Ping time
	double m_pingTime = 0.0;

	//Recieved packets
	//std::deque<DataStream> m_receivedPackets;
	//std::mutex m_receivedPacketsMutex;

	//chat window text
	std::string m_chatText;

	// General broadcast messages
	struct ObjectMessages {
		int m_networkID = -1;
		std::queue<DataStream> m_messageQueue;
		ObjectMessages(int networkID = -1) : m_networkID(networkID) {}
	};
	std::vector<ObjectMessages> m_objectMessages;

	//Client tickrate variables
	Timer m_timer;
	double m_nextTick = 0.0;
	double m_ticktime;

	//Counters for network performance
	//double m_performanceTimer = 0.0;
	//int m_udpReceiveCounter = 0;
	//int m_udpSendCounter = 0;
	//int m_tcpReceiveCounter = 0;
	//int m_tcpSendCounter = 0;
	//int m_udpReceiveCounterPrevious = 0;
	//int m_udpSendCounterPrevious = 0;
	//int m_tcpReceiveCounterPrevious = 0;
	//int m_tcpSendCounterPrevious = 0;
	//int m_udpSentPerSecond = 0;
	//int m_udpReceivedPerSecond = 0;
	//int m_tcpSentPerSecond = 0;
	//int m_tcpReceivedPerSecond = 0;

	//Timer for UDP
	//Timer m_udpTimer;

	//Queue for outgoing packets
	//std::queue<DataStream> m_outGoingPackets;

	//Safely push and pop messages to the outgoing queue
	//std::mutex m_outGoingMutex;

	//Variables for managing the sender thread
	//std::condition_variable m_senderThreadFence;
	//std::mutex m_senderThreadMutex;

	// -- Game specific networking variables -- 

	//drop ID
	int m_dropCounter = 0;

	//Grappling hook data
	GrappleData m_grappleData;

	Timer m_highPingTimer;

	// -- General network functions --

	//Handle the incoming package
	//void handlePackages();

	//Receive something from the server
	//void receivePackageForMultithreaded();
	//void receiveUdpMessage();

	//Send something multithreaded
	//void senderThreadWork();

	//Start receiving packages
	//void startReceivingThread();

	bool m_isAttemptingToConnect = false;

	//Collects and sends a struct of client information to the server with UDP
	void sendClientInfoToServer();

	//Attempt connection to the server
	//bool attemptConnection();

	// -- Game specific network functions --

	//Set readySet to all open slots
	void clearReadySet();

	//Reset score board
	void resetScoreBoard();

	void onConnect() override;
	void onConnectAttemptFailure() override;
	void onDisconnect() override;
	void onMessage(int id, DataStream packet) override;

public:
	// - Singleton -
	static Client* getInstance();
	static ServerConnection* getServerConnection();

	void imguiProperties();
	void imguiNetworkStats();

	// -- General network functions --

	// Server Message Functions
	ServerPacket createServerMessage(ClientToServer::ServerMessage id);
	void sendServerMessage(ClientToServer::ServerMessage id, ProtocolMode mode = ProtocolMode::TCP);
	void sendServerMessage(ServerPacket& packet, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void sendRawServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void sendServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);
	// Lobby Message Functions
	LobbyPacket createLobbyMessage(ClientToServer::LobbyMessage id);
	void sendLobbyMessage(ClientToServer::LobbyMessage id, ProtocolMode mode = ProtocolMode::TCP);
	void sendLobbyMessage(LobbyPacket& packet, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void sendRawLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void sendLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);

	void attemptConnection();
	void disconnect();
	bool isAttemptingToConnect() const;

	ClientId getClientId() const;

	//Runs once every "gameloop"
	void update(double dt);

	//Work given to one thread
	//void run();

	//Runs if we have passed a certain time threshold
	void tick();

	// -- Game specific network functions --

	std::queue<DataStream>* getObjectMessageQueue(int networkID);
	//DataStream createClientPacket() const;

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

	bool claimMineralDrop(int id, int score);

	//Atomic push to outgoing packets
	//void pushToOutGoingPackets(const DataStream& packet);

	// -- In-lobby functions --

	//Set this client's ready status
	void setReady(bool status);

	//Inform the server that we have loaded the map
	void doneLoadingMap();

	//Reset ready statuses
	void resetReadySet();

	//Counting down to start the match, returns true if the countdown has been reset
	bool updateCountDown(double);

	//Join a lobby
	void joinLobby(int id);
	void spectateLobby(int id);

	//Leave a lobby
	void leaveLobby();

	// Create a lobby. Calling client will automatically join the lobby if autoJoin param is true.
	void createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo, bool autoJoin = true);

	// Group functions
	void createGroup();
	void joinGroup(int groupId);
	void leaveGroup();
	void followGroup();

	// Matchmaking functions
	void joinMatchmaking(MatchmakingSearchInfo info);
	void leaveMatchmaking();

	//Helper function for setting the variables in lobby settings
	void setLobbySettings(
		int gameTime,
		int pointsGoal,
		int wormCount,
		int mineralDensity,
		float mapsize,
		uint32_t seed,
		bool teams);

	// -- General network functions --

	//Clear tcp packet
	//void clearTcpPacket();

	//Set the server IP
	//void setServerIP(std::string ip);

	//Public network functions
	void handlePlayerData(std::vector<PlayerData> pd);
	bool getPlayerStatsFromID(int serverID, ServerToClient::ScoreBoardData& stats);
	ServerToClient::ScoreBoardData getPlayerStats(size_t idx);
	size_t getPlayerStatCount();

	//Reset player info, when getting disconnected and reconnecting
	void resetClientInfo();
	//void disconnect();

	//Return true if the scoreBoard is empty
	bool isScoreBoardEmpty() const;

	void changecolor(float3 color);

	bool isConnected() const;


	// -- -- Public variables -- --
	ClientGameState m_gameState = ClientGameState::offline;

	// -- General network variables --
	// 
	////TCP packet that is sent to the server
	//DataStream m_tcpPacket;

	////TCP socket that sends to the server
	//sf::TcpSocket m_senderTcpSocket;
	//sf::TcpSocket m_receiverTcpSocket;

	//Server name
	IpAddress m_serverIp;
	std::wstring m_serverName;

	//True if the network active
	bool m_networkActive = false;

	//Vector of lobbies currently on the server
	std::vector<NetShared::LobbyInfo> m_lobbies;

	////True if sending on UDP as well
	//bool m_useUdp = true;

	// -- Group Variables --
	bool m_inGroup = false;
	NetShared::GroupInfo m_groupInfo;
	bool m_isGroupHost = false;

	// -- Matchmaking Variables --
	bool m_inMatchmaking = false;
	ServerToClient::MatchmakingClientInfo m_matchmakingInfo;

	// -- Lobby variables --

	//Unique number between 0 and 7
	int m_placeInVector = 0;

	//Ready set in lobbies
	std::vector<ServerToClient::ReadySet> m_readySet;
	std::vector<ServerToClient::LobbySpectator> m_lobbySpectators;

	//Score board
	std::array<ServerToClient::ScoreBoardEntry, MAX_PLAYERS_LOBBY> m_scoreBoard;

	//Lobby ID of occupied lobby
	int m_lobbyId = UINT8_MAX;

	//Settings for occupied lobby
	NetShared::LobbySettings m_lobbySettings;

	//Count down timer until match start
	const double c_matchStartTimerStartValue = 4.0;
	double m_matchStartTimer = 0.0;

	//Score board (Needs namechange)
	std::vector<ServerToClient::ScoreBoardData> m_playerStats;

	// -- Player info --
	////Client ID
	//int m_clientId = NULL;

	// Client Player State
	ClientPlayerType m_clientType = ClientPlayerType::None;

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

	// -- In-game variables --

	//Time Limit for current active game session
	float m_gameTimeLimit = 0.0f;

	std::shared_ptr<std::deque<NetShared::PlayerDrop>> m_dropEvents;
	//std::shared_ptr<std::mutex> m_dropEventsMutex;


	std::shared_ptr<std::deque<NetworkPowerup>> m_powerupEvents;
	//std::shared_ptr<std::mutex> m_powerupMutex;

	std::shared_ptr<std::deque<NetworkPowerupBox>> m_powerupBoxEvents;
	//std::shared_ptr<std::mutex> m_powerupBoxMutex;

	std::shared_ptr<std::deque<NetworkDecor>> m_decorDestructionEvents;
	//std::shared_ptr<std::mutex> m_decorDestructionMutex;

	//Vector of enemy players
	std::vector<Enemy> m_enemies;

	NetShared::AnimationEvent m_currentAnimation;

	//Vector of positions of explosions
	std::vector<NetShared::Explosion> m_explosions;

	//Deque of animations to be played
	//std::shared_ptr<std::deque<NetShared::AnimationEvent>> m_animationEvents;
	//std::shared_ptr<std::mutex> m_animationMutex;

	//Vector with information about minerals that have taken damage
	std::vector<NetShared::MineralDamage> m_receivedMineralDamage;

	//Local bomb data that the client is streaming to the server
	std::vector<std::shared_ptr<Dynamite>> m_clientDynamites;
	//std::shared_ptr<std::mutex> m_clientBombMutex;

	//Mineral drop data stream
	std::vector<std::shared_ptr<MineralShard>> m_clientMineralStream;
	std::shared_ptr<std::deque<std::vector<NetShared::MineralDropData>>> m_allMineralStream;
	std::vector<int> m_claimedMineralShards;
	//std::shared_ptr<std::mutex> m_clientMineralDropMutex;
	//std::shared_ptr<std::mutex> m_allMineralDropMutex;

	//Enemy bomb data that the client recieves from the server
	std::shared_ptr<std::deque<std::vector<NetShared::PlayerBomb>>> m_bombDataStream;
	//std::shared_ptr<std::mutex> m_enemyBombMutex;

	//If the game has teams in it
	bool m_teams = false;
};

template<typename STRUCT>
inline void Client::sendRawServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, ProtocolMode mode)
{
	ServerConnection::send<STRUCT>(id, data, mode);
}

template<typename STRUCT>
inline void Client::sendServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, ProtocolMode mode)
{
	DataStream packet = createServerMessage(id);
	packet << data;
	ServerConnection::send(packet, mode);
}

template<typename STRUCT>
inline void Client::sendRawLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, ProtocolMode mode)
{
	DataStream packet = createLobbyMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	ServerConnection::send(packet, mode);
}

template<typename STRUCT>
inline void Client::sendLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, ProtocolMode mode)
{
	DataStream packet = createLobbyMessage(id);
	packet << data;
	ServerConnection::send(packet, mode);
}
