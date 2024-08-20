#pragma once
#include "Timer.h"
#include "NetworkUtility.h"
#include "Dynamite.h"
#include "MineralShard.h"
#include "ServerConnection.h"
#include "NetworkIdSystem.h"
#include "GameServer.h"

#include "LobbyManager.h"
#include "I_ClientManager.h"
#include "EngineClientConnection.h"
#include "GameServer.h"

#define CLIENT_TICK_RATE 60.0

typedef DataStream ServerPacket;
typedef DataStream LobbyPacket;

enum class GameConnectionType {
	Host,
	Client,
	Offline
};

class Client : ServerConnection {
public:
	
private:
	//Singleton
	static Client m_this;

	Client();
	~Client();

	LobbyManager m_lobbyManager;

	/* Network Connection */
	std::unique_ptr<GameServer> m_gameServer;
	std::unique_ptr<I_ClientManager> m_clientManager;
	EngineClientConnection* m_engineClientConnection = nullptr;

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
	std::vector<std::unique_ptr<ObjectMessages>> m_objectMessages;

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

	// Loadout data
	PlayerLoadoutInfo m_playerLoadoutInfo;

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
	static GameServer* getGameServer();

	void imguiProperties();
	void imguiNetworkStats();

	std::string getName() const;
	const NetShared::LobbySettings& getLobbySettings() const;

	// -- General network functions --

	void networkInitiate();
	void networkShutdown();

	GameConnectionType getGameConnectionType() const;

	// Server Message Functions
	ServerPacket createServerMessage(ClientToServer::ServerMessage id);
	void sendServerMessage(ClientToServer::ServerMessage id, bool reliable = true);
	void sendServerMessage(ServerPacket& packet, bool reliable = true);
	template<typename STRUCT>
	void sendServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, bool reliable = true);
	// Lobby Message Functions
	LobbyPacket createLobbyMessage(ClientToServer::LobbyMessage id);
	void sendLobbyMessage(ClientToServer::LobbyMessage id, bool reliable = true);
	void sendLobbyMessage(LobbyPacket& packet, bool reliable = true);
	template<typename STRUCT>
	void sendLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, bool reliable = true);

	// Messages
	DataStream createMessageToServer(ClientToServer::Message id);
	void sendMessageToServer(ClientToServer::Message id, bool reliable = true);
	void sendMessageToServer(DataStream& packet, bool reliable = true);
	template<typename STRUCT>
	void sendMessageToServer(ClientToServer::Message id, const STRUCT& data, bool reliable = true);

	DataStream createMessageToClients(ServerToClient::Message id);
	void sendMessageToClients(ServerToClient::Message id, bool reliable = true);
	void sendMessageToClients(DataStream& packet, bool reliable = true);
	template<typename STRUCT>
	void sendMessageToClients(ServerToClient::Message id, const STRUCT& data, bool reliable = true);

	// Calls onMessage_selfInvoke on local client manager.
	// Use with caution and only use if necessary.
	// The packet is expected to come from a host so it need to be formatted correctly.
	void sendMessageToSelf(DataStream& packet);

	void attemptConnection();
	void disconnect();
	bool isAttemptingToConnect() const;

	ClientID getClientId() const;
	CSteamID getSteamId() const;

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
	void addScore(ClientID clientIdClaimer, int score);
	void startDigAnimation();
	void dealDamageToPlayer(ClientID id, float dmg, ClientID sourceID, NetShared::DamageType damageType, float3 knockback);
	void dealDamageToMineral(NetworkID id, int dmg);
	void addHealth(float health);
	void depositMinerals(ClientID cidClaimer, int bankId, int nrOfMinerals);
	void createDrop(ClientID clientId, float3 pos, int score);
	void removeDrop(ClientID cidReceiver, NetworkID id);
	void respawn(ClientID clientId);

	//Grapple functions
	void startGrapple(bool state, float3 pos, float3 dir);
	void stopGrapple(bool state);

	// Player Loadout Info
	const PlayerLoadoutInfo& getPlayerLoadoutInfo() const;
	PlayerLoadoutInfo& getPlayerLoadoutInfo();

	// -- In-lobby functions --

	//Inform the server that we have loaded the map
	void doneLoadingMap();

	//Reset ready statuses
	void resetReadySet();

	//Join a lobby
	void joinLobby(CLobbyID id);
	void spectateLobby(LobbyID id);

	//Leave a lobby
	void leaveLobby();

	// Create a lobby. Calling client will automatically join the lobby if autoJoin param is true.
	void createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo, bool autoJoin = true);

	LobbyManager& getLobbyManager() { return m_lobbyManager; }
	const LobbyManager& getLobbyManager() const { return m_lobbyManager; }

	// Group functions
	void createGroup();
	void joinGroup(GroupID groupId);
	void leaveGroup();
	void followGroup();

	// Matchmaking functions
	void joinMatchmaking(MatchmakingSearchInfo info);
	void leaveMatchmaking();

	// -- General network functions --

	//Public network functions
	void handlePlayerData(std::vector<PlayerData> pd);
	bool getPlayerStatsFromID(ClientID serverID, ServerToClient::ScoreBoardData& stats);
	ServerToClient::ScoreBoardData getPlayerStats(size_t idx);
	size_t getPlayerStatCount();

	void syncTerrainDestruction(float3 position, float radius, NetShared::TerrainDestructionCause cause);

	//Return true if the scoreBoard is empty
	bool isScoreBoardEmpty() const;

	bool isConnected() const;

	// Return true if client is lobby host
	bool isHost() const;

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
	//NetShared::LobbySettings m_lobbySettings;

	//Score board (Needs namechange)
	std::vector<ServerToClient::ScoreBoardData> m_playerStats;

	// -- Player info --

	// Client Player State
	ClientPlayerType m_clientType = ClientPlayerType::None;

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

	//Deque of animations to be played
	//std::shared_ptr<std::deque<NetShared::AnimationEvent>> m_animationEvents;

	//Vector with information about minerals that have taken damage
	std::vector<NetShared::MineralDamage> m_receivedMineralDamage;

	//If the game has teams in it
	bool m_teams = false;

	//True if Steam connection was succesful
	bool m_steamConnected = false;
};

template<typename STRUCT>
inline void Client::sendServerMessage(ClientToServer::ServerMessage id, const STRUCT& data, bool reliable)
{
	DataStream packet = createServerMessage(id);
	packet << data;
	ServerConnection::send(packet, reliable);
}

template<typename STRUCT>
inline void Client::sendLobbyMessage(ClientToServer::LobbyMessage id, const STRUCT& data, bool reliable)
{
	DataStream packet = createLobbyMessage(id);
	packet << data;
	ServerConnection::send(packet, reliable);
}

template<typename STRUCT>
inline void Client::sendMessageToServer(ClientToServer::Message id, const STRUCT& data, bool reliable)
{
	DataStream packet = createMessageToServer(id);
	packet << data;
	sendMessageToServer(packet, reliable);
}

template<typename STRUCT>
inline void Client::sendMessageToClients(ServerToClient::Message id, const STRUCT& data, bool reliable)
{
	DataStream packet = createMessageToClients(id);
	packet << data;
	sendMessageToClients(packet, reliable);
}
