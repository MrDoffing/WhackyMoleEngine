#pragma once
#include "NetworkUtility.h"
#include "GameServer.h"
#include "GameServerConnection.h"
#include "LobbyManager.h"
#include "LeaderboardManager.h"
#include "StatsManager.h"

// Note: Online if non-zero.
enum class GameConnectionType {
	Offline = 0,
	Client = 1,
	Host = 2
};

namespace Apps {
	static const AppId_t DreadlineNetQuota = 3576880;
};

class Network {
private:
	//Singleton
	static Network m_this;

	Network();
	~Network();

	LobbyManager m_lobbyManager;

	StatsManager m_statsManager;

	/* Network Connection */
	std::unique_ptr<GameServer> m_gameServer;
	std::unique_ptr<GameServerConnection> m_serverConnection;

	// -- General networking variables -

	//Ping time
	double m_pingTime = 0.0;

	// -- Game specific networking variables -- 

	// Network Id generator
	NetworkID m_netIdGen_local = 1; // id generator used when offline (in sandbox mode) (zero is considered invalid)

	// Loadout data
	PlayerLoadoutInfo m_playerLoadoutInfo;

	// Leaderboard manager
	LeaderboardManager m_leaderboardManager;

public:
	// - Singleton -
	static Network* getInstance();
	static GameServer* getGameServer();

	LobbyManager& getLobbyManager() { return m_lobbyManager; }
	LeaderboardManager& getLeaderboardManager() { return m_leaderboardManager; }
	StatsManager& getStatsManager() { return m_statsManager; }

	ClientID getClientId() const;
	CSteamID getSteamId() const;
	std::string getName() const;

	// -- General network functions --

	void networkInitiate();
	void networkShutdown();
	void imguiNetworkStats();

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
	void update(float dt);

	// -- Game specific network functions --

	std::queue<DataStream>* getObjectMessageQueue(NetworkID networkID, NetworkObjectAllocation::Enum allocationType);

	// Player Loadout Info
	const PlayerLoadoutInfo& getPlayerLoadoutInfo() const;
	PlayerLoadoutInfo& getPlayerLoadoutInfo();

	// -- In-lobby functions --

	//Inform the server that we have loaded the map
	void doneLoadingMap();

	// -- General network functions --

	void syncTerrainDestruction(float3 position, float radius, float smoothingDataRange, NetShared::TerrainDestructionCause cause);

	bool userOwnsApp(AppId_t appId) const;

	// -- In-game variables --

	//True if Steam connection was succesful
	bool m_steamConnected = false;

	struct PostMatchScoreboard {
		LobbySettings m_settings;
		std::map<size_t, LobbyTeamInfo> m_teamsInfo; // teamIndex coupled with team info
		ServerToClient::Scoreboard m_scoreboard;
	};
	PostMatchScoreboard m_postMatchScoreboard; // only used to transfer info from PlayState to PostMatchScoreState
};

template<typename STRUCT>
inline void Network::sendMessageToServer(ClientToServer::Message id, const STRUCT& data, bool reliable)
{
	DataStream packet = createMessageToServer(id);
	packet << data;
	sendMessageToServer(packet, reliable);
}

template<typename STRUCT>
inline void Network::sendMessageToClients(ServerToClient::Message id, const STRUCT& data, bool reliable)
{
	DataStream packet = createMessageToClients(id);
	packet << data;
	sendMessageToClients(packet, reliable);
}
