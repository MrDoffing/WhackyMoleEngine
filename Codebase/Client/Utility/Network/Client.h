#pragma once
#include "NetworkUtility.h"
#include "GameServer.h"
#include "LobbyManager.h"
#include "I_ClientManager.h"
#include "EngineClientConnection.h"

// Note: Online if non-zero.
enum class GameConnectionType {
	Offline = 0,
	Client = 1,
	Host = 2
};

class Client {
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

	// -- Game specific networking variables -- 

	// Network Id generator
	NetworkID m_netIdGen_local = 1; // id generator used when offline (in sandbox mode) (zero is considered invalid)

	// Loadout data
	PlayerLoadoutInfo m_playerLoadoutInfo;

public:
	// - Singleton -
	static Client* getInstance();
	static GameServer* getGameServer();

	void imguiProperties();

	ClientID getClientId() const;
	CSteamID getSteamId() const;
	std::string getName() const;
	const NetShared::LobbySettings& getLobbySettings() const;

	// -- General network functions --

	void networkInitiate();
	void networkShutdown();

	GameConnectionType getGameConnectionType() const;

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

	NetworkID generateNetworkId();
	void freeNetworkId(NetworkID networkId);

	//Runs once every "gameloop"
	void update(double dt);

	// -- Game specific network functions --

	std::queue<DataStream>* getObjectMessageQueue(NetworkID networkID, NetworkObjectAllocation::Enum allocationType);

	// Player Loadout Info
	const PlayerLoadoutInfo& getPlayerLoadoutInfo() const;
	PlayerLoadoutInfo& getPlayerLoadoutInfo();

	// -- In-lobby functions --

	//Inform the server that we have loaded the map
	void doneLoadingMap();

	//Join/leave lobby
	void joinLobby(CLobbyID id);
	void leaveLobby();

	// Create a lobby. Calling client will automatically join the lobby if autoJoin param is true.
	void createLobby(const NetShared::LobbyCreationInfo& lobbyCreationInfo);

	LobbyManager& getLobbyManager() { return m_lobbyManager; }
	const LobbyManager& getLobbyManager() const { return m_lobbyManager; }

	// -- General network functions --

	void syncTerrainDestruction(float3 position, float radius, float smoothingDataRange, NetShared::TerrainDestructionCause cause);

	// -- -- Public variables -- --
	ClientGameState m_gameState = ClientGameState::offline;

	// -- In-game variables --

	//Time Limit for current active game session
	float m_gameTimeLimit = 0.0f;

	//True if Steam connection was succesful
	bool m_steamConnected = false;

	std::vector<ServerToClient::ScoreBoardEntry> m_scoreBoard; // only used to convey info between playState and scoreUIState

};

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
