#pragma once
#include "Timer.h"
#include "NetworkUtility.h"
#include "Dynamite.h"
#include "MineralShard.h"
#include "ServerConnection.h"
#include "NetworkIdSystem.h"

#define CLIENT_TICK_RATE 60.0

typedef DataStream ServerPacket;
typedef DataStream LobbyPacket;

class Client : ServerConnection {
public:

private:
	//Singleton
	static Client m_this;

	Client();
	~Client();

	// -- General networking variables -

	//Ping time
	double m_pingTime = 0.0;

	//chat window text
	std::string m_chatText;

	// General broadcast messages
	struct ObjectMessages {
		NetworkID m_networkID = NETWORK_ID_NULL;
		std::queue<DataStream> m_messageQueue;
		ObjectMessages(NetworkID networkID = NETWORK_ID_NULL) : m_networkID(networkID) {}
	};
	std::vector<ObjectMessages> m_objectMessages;

	// Scene Messages
	std::queue<DataStream> m_sceneMessageQueue;

	//Client tickrate variables
	Timer m_timer;
	double m_nextTick = 0.0;
	double m_ticktime;

	// -- Game specific networking variables -- 

	// Network Id generator
	NetworkIdGenerator m_netIdGen;
	NetworkID m_netIdGen_local = 1; // id generator used when offline (in sandbox mode) (zero is considered invalid)

	//Grappling hook data
	GrappleData m_grappleData;

	// -- General network functions --

	bool m_isAttemptingToConnect = false;

	//Collects and sends a struct of client information to the server with UDP
	void sendClientInfoToServer();

	// -- Game specific network functions --

	//Set readySet to all open slots
	void clearReadySet();

	//Reset score board
	void resetScoreBoard();

	//Reset player info, when getting disconnected and reconnecting
	void resetClientInfo();

	// Server Events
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
	void sendServerMessage(ClientToServer::ServerMessage id, bool reliable = true);
	void sendServerMessage(ServerPacket& packet, bool reliable = true);
	template<typename STRUCT>
	void sendRawServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, bool reliable = true);
	template<typename STRUCT>
	void sendServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, bool reliable = true);
	// Lobby Message Functions
	LobbyPacket createLobbyMessage(ClientToServer::LobbyMessage id);
	void sendLobbyMessage(ClientToServer::LobbyMessage id, bool reliable = true);
	void sendLobbyMessage(LobbyPacket& packet, bool reliable = true);
	template<typename STRUCT>
	void sendRawLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, bool reliable = true);
	template<typename STRUCT>
	void sendLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, bool reliable = true);

	void attemptConnection();
	void disconnect();
	bool isAttemptingToConnect() const;

	ClientID getClientId() const;

	NetworkID generateNetworkId();
	void freeNetworkId(NetworkID networkId);

	//Runs once every "gameloop"
	void update(double dt);

	//Runs if we have passed a certain time threshold
	void tick();

	// -- Game specific network functions --

	std::queue<DataStream>* getObjectMessageQueue(NetworkID networkID);
	std::queue<DataStream>& getSceneMessageQueue();

	//In-game events
	void addScore(int score);
	void startDigAnimation();
	void dealDamageToPlayer(ClientID id, float dmg, ClientID sourceID, NetShared::DamageType damageType);
	void dealDamageToMineral(NetworkID id, int dmg);
	void addHealth(float health);
	void depositMinerals(int nrOfMinerals);
	void createDrop(float3 pos, int score);
	void removeDrop(NetworkID id);
	void addExplosion(NetShared::Explosion exp);
	void respawn();

	//Atomic pushback of dynamites
	void addToClientDynamites(std::shared_ptr<Dynamite> d);

	//Automatic pushback of mineral drops
	void addToClientMineralDropStream(std::shared_ptr<MineralShard> m);

	//Grapple functions
	void startGrapple(bool state, float3 pos, float3 dir);
	void stopGrapple(bool state);

	bool claimMineralDrop(NetworkID id, int score);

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
	void joinLobby(LobbyID id);
	void spectateLobby(LobbyID id);

	//Leave a lobby
	void leaveLobby();

	// Create a lobby. Calling client will automatically join the lobby if autoJoin param is true.
	void createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo, bool autoJoin = true);

	// Group functions
	void createGroup();
	void joinGroup(GroupID groupId);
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

	//Public network functions
	void handlePlayerData(std::vector<PlayerData> pd);
	bool getPlayerStatsFromID(ClientID serverID, ServerToClient::ScoreBoardData& stats);
	ServerToClient::ScoreBoardData getPlayerStats(size_t idx);
	size_t getPlayerStatCount();

	//Return true if the scoreBoard is empty
	bool isScoreBoardEmpty() const;

	void changecolor(float3 color);
	void changePlayerName(std::string name);

	bool isConnected() const;

	// -- -- Public variables -- --
	ClientGameState m_gameState = ClientGameState::offline;

	// -- General network variables --

	//Server name
	IpAddress m_serverIp;
	std::wstring m_serverName;

	//True if the network active
	bool m_networkActive = false;

	//Vector of lobbies currently on the server
	std::vector<NetShared::LobbyInfo> m_lobbies;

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
	LobbyID m_lobbyId = LOBBY_ID_NULL;

	//Settings for occupied lobby
	NetShared::LobbySettings m_lobbySettings;

	//Count down timer until match start
	const double c_matchStartTimerStartValue = 4.0;
	double m_matchStartTimer = 0.0;

	//Score board (Needs namechange)
	std::vector<ServerToClient::ScoreBoardData> m_playerStats;

	// -- Player info --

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


	std::shared_ptr<std::deque<NetworkPowerup>> m_powerupEvents;

	std::shared_ptr<std::deque<NetworkPowerupBox>> m_powerupBoxEvents;

	std::shared_ptr<std::deque<NetworkDecor>> m_decorDestructionEvents;

	//Vector of enemy players
	std::vector<Enemy> m_enemies;

	NetShared::AnimationEvent m_currentAnimation;

	//Vector of positions of explosions
	std::vector<NetShared::Explosion> m_explosions;

	//Deque of animations to be played
	//std::shared_ptr<std::deque<NetShared::AnimationEvent>> m_animationEvents;

	//Vector with information about minerals that have taken damage
	std::vector<NetShared::MineralDamage> m_receivedMineralDamage;

	//Local bomb data that the client is streaming to the server
	std::vector<std::shared_ptr<Dynamite>> m_clientDynamites;

	//Mineral drop data stream
	std::vector<std::shared_ptr<MineralShard>> m_clientMineralStream;
	std::shared_ptr<std::deque<std::vector<NetShared::MineralDropData>>> m_allMineralStream;
	std::vector<NetworkID> m_claimedMineralShards;

	//Enemy bomb data that the client recieves from the server
	std::shared_ptr<std::deque<std::vector<NetShared::PlayerBomb>>> m_bombDataStream;

	//If the game has teams in it
	bool m_teams = false;
};

template<typename STRUCT>
inline void Client::sendRawServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, bool reliable)
{
	ServerConnection::send<STRUCT>(id, data, reliable);
}

template<typename STRUCT>
inline void Client::sendServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, bool reliable)
{
	DataStream packet = createServerMessage(id);
	packet << data;
	ServerConnection::send(packet, reliable);
}

template<typename STRUCT>
inline void Client::sendRawLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, bool reliable)
{
	DataStream packet = createLobbyMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	ServerConnection::send(packet, reliable);
}

template<typename STRUCT>
inline void Client::sendLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, bool reliable)
{
	DataStream packet = createLobbyMessage(id);
	packet << data;
	ServerConnection::send(packet, reliable);
}
