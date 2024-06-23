#include "pch.h"
#include "Client.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Controls.h"
#include "Events.h"
#include "Settings.h"

Client Client::m_this;

Client::Client()
{
	//m_clientId = NULL;
	m_name = "Player";
	//m_runThread = false;
	m_chatText.clear();
	m_chatText.append("Client initialised\n");
	m_nextTick = m_timer.getTimePassed();

	m_ticktime = 1.0 / CLIENT_TICK_RATE;

	m_playerColor = float3(0.8f, 0.8f, 0.8f);

	m_dropEvents = std::make_shared<std::deque<NetShared::PlayerDrop>>();
	m_powerupEvents = std::make_shared<std::deque<NetworkPowerup>>();
	m_powerupBoxEvents = std::make_shared<std::deque<NetworkPowerupBox>>();
	m_decorDestructionEvents = std::make_shared<std::deque<NetworkDecor>>();
}

Client::~Client()
{
}

void Client::OnLobbyCreated(LobbyCreated_t* pCallback)
{
	CLobbyID lobbyId = CSteamID(pCallback->m_ulSteamIDLobby);
	switch (pCallback->m_eResult)
	{
	case EResult::k_EResultOK:
		ErrorLogger::log("(Client::OnLobbyCreated) Lobby created. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby));
		startGameServer();
		SteamMatchmaking()->SetLobbyGameServer(lobbyId, INADDR_ANY, SERVER_PORT, lobbyId);
		SteamMatchmaking()->SetLobbyData(lobbyId, "name", wstr2str(m_activeLobbyCreationInfo.name).c_str()); // string
		SteamMatchmaking()->SetLobbyData(lobbyId, "gamemode", std::to_string((int)m_activeLobbyCreationInfo.gamemode).c_str()); // int
		SteamMatchmaking()->SetLobbyData(lobbyId, "isCustom", std::to_string((int)m_activeLobbyCreationInfo.isCustom).c_str()); // bool
		break;
	case EResult::k_EResultNoConnection:
		ErrorLogger::logWarning("(Client::OnLobbyCreated) Returned with failure (No Connection)!");
		break;
	case EResult::k_EResultTimeout:
		ErrorLogger::logWarning("(Client::OnLobbyCreated) Returned with failure (Timeout)!");
		break;
	case EResult::k_EResultFail:
		ErrorLogger::logWarning("(Client::OnLobbyCreated) Returned with failure (Fail)!");
		break;
	case EResult::k_EResultAccessDenied:
		ErrorLogger::logWarning("(Client::OnLobbyCreated) Returned with failure (Denied)!");
		break;
	case EResult::k_EResultLimitExceeded:
		ErrorLogger::logWarning("(Client::OnLobbyCreated) Returned with failure (Limit Exceeded)!");
		break;
	default:
		break;
	}
}

void Client::OnLobbyEnter(LobbyEnter_t* pCallback)
{
	bool isServerHost = (m_gameServer.get() != nullptr);
	switch (pCallback->m_EChatRoomEnterResponse)
	{
	case k_EChatRoomEnterResponseSuccess:
		m_gameState = ClientGameState::lobby;
		m_activeLobbyId = pCallback->m_ulSteamIDLobby;
		// Need to set if player or spectator.
		// m_clientType = ?

		if (!isServerHost) {
			// Connect to game server
			CSteamID lobbyOwnerSteamId = SteamMatchmaking()->GetLobbyOwner(pCallback->m_ulSteamIDLobby);
			ServerConnection::connect(lobbyOwnerSteamId);
		}

		break;
	case k_EChatRoomEnterResponseError:
		ErrorLogger::logWarning("(Client::onLobbyEnter) Failed entering lobby!");
		break;
	default:
		LOG_ERROR("LobbyEnter_t callback returned invalid enter response!");
		break;
	}
}

void Client::OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback)
{
	if (pCallback->m_bSuccess) {
		ErrorLogger::log("(Client::OnLobbyDataUpdate) Lobby data update received. LobbyId: " + std::to_string(pCallback->m_ulSteamIDLobby) + " MemberId: " + std::to_string(pCallback->m_ulSteamIDMember));
	}
	else {
		ErrorLogger::logWarning("(Client::OnLobbyDataUpdate) Lobby data update is invalid!");
	}
}

void Client::clearReadySet()
{
	for (size_t i = 0; i < m_readySet.size(); i++)
	{
		m_readySet.at(i).name = L"Open slot";
		m_readySet.at(i).playerId = NULL;
		m_readySet.at(i).readyState = false;
	}
}

Client* Client::getInstance()
{
	return &m_this;
}

ServerConnection* Client::getServerConnection()
{
	return &m_this;
}

void Client::imguiProperties()
{
	ImGui::BulletText("Player: %i", getClientId());
	ImGui::BulletText("Name: %s", m_name);
}

void Client::imguiNetworkStats()
{
	ServerConnection::imguiNetworkStats();
}

void Client::handlePlayerData(std::vector<PlayerData> playerData)
{
	//Create info string for lobby list
	m_playerStats.clear(); //Todo: Rewrite this to make smarter
	for (int i = 0; i < playerData.size(); i++)
	{
		if (playerData.at(i).playerId == getClientId())
			m_pingTime = playerData.at(i).pingTime;

		ServerToClient::ScoreBoardData sbd;
		sbd.name = playerData.at(i).playerName;
		sbd.color = playerData.at(i).color;
		sbd.ping = (float)playerData.at(i).pingTime;
		sbd.inventory = playerData.at(i).scoreInventory;
		sbd.bank = playerData.at(i).scoreBank;
		sbd.id = playerData.at(i).playerId;
		m_playerStats.push_back(sbd);
	}

	//Update or create enemy players
	for (int i = 0; i < playerData.size(); i++)
	{
		bool isLocalHost = (playerData.at(i).playerId == getClientId());
		if (!isLocalHost)
		{

			bool exists = false;
			for (int j = 0; j < m_enemies.size(); j++)
			{
				if (playerData.at(i).playerId == m_enemies.at(j).id)
				{
					exists = true;
					m_enemies.at(j).pos = playerData.at(i).positions;
					m_enemies.at(j).health = playerData.at(i).health;
					m_enemies.at(j).dead = playerData.at(i).dead;
					m_enemies.at(j).scoreInventory = playerData.at(i).scoreInventory;
					m_enemies.at(j).scoreBank = playerData.at(i).scoreBank;
					m_enemies.at(j).dir = playerData.at(i).directions;
					m_enemies.at(j).rot = playerData.at(i).rotation;
					m_enemies.at(j).color = playerData.at(i).color;
					m_enemies.at(j).gd = playerData.at(i).gd;
					m_enemies.at(j).name = playerData.at(i).playerName;
					m_enemies.at(j).animation = playerData.at(i).anim;
					m_enemies.at(j).ping = playerData.at(i).pingTime;

					break;
				}
			}

			if (!exists)
			{
				Enemy e;
				e.id = playerData.at(i).playerId;
				e.isBot = playerData.at(i).isBot;
				e.name = playerData.at(i).playerName;
				e.pos = playerData.at(i).positions;
				e.health = playerData.at(i).health;
				e.dead = playerData.at(i).dead;
				e.scoreInventory = playerData.at(i).scoreInventory;
				e.scoreBank = playerData.at(i).scoreBank;
				e.rot = playerData.at(i).rotation;
				e.dir = playerData.at(i).directions;
				e.color = playerData.at(i).color;
				e.gd = playerData.at(i).gd;
				m_enemies.push_back(e);
			}
		}
		else
		{
			m_playerHealth = playerData.at(i).health;
			m_dead = playerData.at(i).dead;
			m_playerScoreInventory = playerData.at(i).scoreInventory;
			m_playerColor = playerData.at(i).color;
			if (!m_teams)
				m_playerScoreBank = playerData.at(i).scoreBank;
			m_placeInVector = i;
		}
	}

	//Remove players not in lobby
	for (int i = 0; i < m_enemies.size(); i++)
	{
		bool exists = false;
		for (int j = 0; j < playerData.size(); j++)
		{
			if (m_enemies.at(i).id == playerData.at(j).playerId)
				exists = true;
		}

		if (!exists)
			m_enemies.erase(m_enemies.begin() + i);
	}
}

bool Client::getPlayerStatsFromID(ClientID serverID, ServerToClient::ScoreBoardData& stats)
{
	bool found = false;
	for (size_t ists = 0; ists < m_playerStats.size(); ists++)
	{
		if (m_playerStats[ists].id == serverID)
		{
			stats = m_playerStats[ists];
			found = true;
			break;
		}
	}
	return found;
}

ServerToClient::ScoreBoardData Client::getPlayerStats(size_t idx)
{
	ServerToClient::ScoreBoardData ret = m_playerStats[idx];
	return ret;
}

size_t Client::getPlayerStatCount()
{
	size_t count = m_playerStats.size();
	return count;
}

void Client::syncTerrainDestruction(float3 position, float radius, NetShared::TerrainDestructionCause cause)
{
	NetShared::TerrainDestruction data;
	data.position = position;
	data.radius = radius;
	data.destructionCause = cause;
	sendLobbyMessage(ClientToServer::LobbyMessage::TerrainDestruction, data);
}

void Client::sendClientInfoToServer() //UDP
{
	ClientInformation clientInfo;
	clientInfo.lobbyIndex = m_lobbyId;
	clientInfo.clientId = ServerConnection::getClientId();
	clientInfo.color = m_playerColor;
	clientInfo.gd = m_grappleData;
	clientInfo.position = Graphics::getInstance()->getCamera(0).getPosition();
	clientInfo.rotation = Graphics::getInstance()->getCamera(0).getRotation();
	clientInfo.animation = m_currentAnimation;

	bool reliable = false;
	sendLobbyMessage(ClientToServer::LobbyMessage::PlayerData_UDP, clientInfo, reliable); // not reliable
}

void Client::dealDamageToPlayer(ClientID id, float dmg, ClientID sourceID, NetShared::DamageType damageType, float3 knockback)
{
	if (m_gameState != ClientGameState::offline)
	{
		ClientToServer::PlayerDamage de;
		de.dmg = dmg;
		de.targetID = id;
		de.damageSourceID = sourceID;
		de.damageType = damageType;
		de.knockback = knockback;

		sendLobbyMessage(ClientToServer::LobbyMessage::Damage, de);
	}
}

void Client::dealDamageToMineral(NetworkID id, int dmg)
{
	if (m_gameState != ClientGameState::offline)
	{
		NetShared::MineralDamage mde;
		mde.playerId = getClientId();
		mde.mineralId = id;
		mde.dmg = dmg;

		sendLobbyMessage(ClientToServer::LobbyMessage::Mineral, mde);
	}
}

std::queue<DataStream>* Client::getObjectMessageQueue(NetworkID networkID)
{
	for (size_t i = 0; i < m_objectMessages.size(); i++)
		if (m_objectMessages[i]->m_networkID == networkID)
			return &m_objectMessages[i]->m_messageQueue;
	return nullptr;
}

std::queue<DataStream>& Client::getSceneMessageQueue()
{
	return m_sceneMessageQueue;
}

void Client::addScore(ClientID clientIdClaimer, int score)
{
	if (m_gameState != ClientGameState::offline)
	{
		NetShared::ClaimedBagScore data;
		data.clientId_claimer = clientIdClaimer;
		data.score = score;
		sendLobbyMessage(ClientToServer::LobbyMessage::Score, data);
	}
}

void Client::createDrop(ClientID clientId, float3 pos, int score)
{
	if (m_gameState != ClientGameState::offline)
	{
		NetShared::PlayerDrop de;
		de.active = true;
		de.remove = false;
		de.dropId = generateNetworkId();
		de.sourceId = clientId;
		de.position = pos;
		de.score = score;

		sendLobbyMessage(ClientToServer::LobbyMessage::Drop, de);
	}
}

void Client::removeDrop(ClientID cidReceiver, NetworkID id)
{
	if (m_gameState != ClientGameState::offline)
	{
		NetShared::PlayerDrop de;
		de.active = true;
		de.remove = true;
		de.dropId = id;
		de.recieverId = cidReceiver;

		sendLobbyMessage(ClientToServer::LobbyMessage::Drop, de);
	}
}

void Client::respawn(ClientID clientId)
{
	if (m_gameState != ClientGameState::offline)
	{
		sendLobbyMessage(ClientToServer::LobbyMessage::Respawn, clientId);
	}
}

void Client::resetClientInfo()
{
	std::cout << "resetClientInfo(): Disconnecting..." << std::endl;

	m_networkActive = false;
	m_lobbyId = LOBBY_ID_NULL;
	m_gameState = ClientGameState::offline;
	m_inGroup = false;
	m_groupInfo = NetShared::GroupInfo();
	m_isGroupHost = false;

	m_isAttemptingToConnect = false;

	m_playerStats.clear();
	m_enemies.clear();

	m_netIdGen.reset();
}

void Client::resetScoreBoard()
{
	for (size_t i = 0; i < m_scoreBoard.size(); i++)
		m_scoreBoard[i] = ServerToClient::ScoreBoardEntry();
}
ServerPacket Client::createServerMessage(ClientToServer::ServerMessage id)
{
	return (ServerPacket)ServerConnection::createMessage((int)id);
}
void Client::sendServerMessage(ClientToServer::ServerMessage id, bool reliable)
{
	send((INT32)id, reliable);
}
void Client::startGameServer()
{
	m_gameServer = std::make_unique<GameServer>();
}

void Client::sendServerMessage(ServerPacket& packet, bool reliable)
{
	ServerConnection::send(packet, reliable);
}
LobbyPacket Client::createLobbyMessage(ClientToServer::LobbyMessage id)
{
	DataStream packet = ServerConnection::createMessage((INT32)ClientToServer::ServerMessage::MessageToLobby);
	packet << m_lobbyId;
	packet << (INT32)id;
	return packet;
}
void Client::sendLobbyMessage(ClientToServer::LobbyMessage id, bool reliable)
{
	DataStream packet = createLobbyMessage(id);
	ServerConnection::send(packet, reliable);
}
void Client::sendLobbyMessage(LobbyPacket& packet, bool reliable)
{
	ServerConnection::send(packet, reliable);
}
void Client::onConnect()
{
	m_lobbyId = LOBBY_ID_NULL;
	m_chatText.append("Connected to server\n");
	m_gameState = ClientGameState::lobbyList;
	m_isAttemptingToConnect = false;
	m_networkActive = true;

	sendServerMessage(ClientToServer::ServerMessage::SetName, m_name);
}

void Client::onConnectAttemptFailure()
{
	m_isAttemptingToConnect = false;
	m_networkActive = false;
	ErrorLogger::logWarning("Failed connecting to server!");
}

void Client::onDisconnect()
{
	resetClientInfo();
}

void Client::onMessage(int id, DataStream receivedPacket)
{
	ServerToClient::packageType type = (ServerToClient::packageType)id;
	if (type == ServerToClient::packageType::Ping && m_lobbyId != LOBBY_ID_NULL)
	{
		sendLobbyMessage(ClientToServer::LobbyMessage::Ping);
	}
	else if (type == ServerToClient::packageType::AllocNetworkRangeId) {
		NetworkRangeID networkRangeId;
		receivedPacket >> networkRangeId;
		m_netIdGen.initialize(networkRangeId);
	}
	else if (type == ServerToClient::packageType::TimeLimit)
	{
		receivedPacket >> m_gameTimeLimit;
	}
	else if (type == ServerToClient::packageType::Mineral)
	{
		std::vector<NetShared::MineralDamage> vec;
		receivedPacket >> vec;

		for (int i = 0; i < vec.size(); i++)
		{
			m_receivedMineralDamage.push_back(vec.at(i));
		}
	}
	else if (type == ServerToClient::packageType::Drop)
	{
		std::vector<NetShared::PlayerDrop> vec;
		receivedPacket >> vec;

		for (int i = 0; i < vec.size(); i++)
		{
			m_dropEvents->push_back(vec.at(i));
		}
	}
	else if (type == ServerToClient::packageType::PowerupEvent)
	{
		std::vector<NetworkPowerup> vec;
		receivedPacket >> vec;

		for (int i = 0; i < vec.size(); i++)
		{
			m_powerupEvents->push_back(vec.at(i));
		}
	}
	else if (type == ServerToClient::packageType::PowerupBoxEvent)
	{
		std::vector<NetworkPowerupBox> vec;
		receivedPacket >> vec;
		for (int i = 0; i < vec.size(); i++)
		{
			m_powerupBoxEvents->push_back(vec.at(i));
		}
	}
	else if (type == ServerToClient::packageType::DamageDecorEvent)
	{
		std::vector<NetworkDecor> vec;
		receivedPacket >> vec;

		for (int i = 0; i < vec.size(); i++)
		{
			m_decorDestructionEvents->push_back(vec.at(i));
		}
	}
	else if (type == ServerToClient::packageType::ReadyData)
	{
		std::vector<ServerToClient::ReadySet> vec;
		receivedPacket >> vec;
		m_readySet.clear();
		m_readySet = vec;
	}
	else if (type == ServerToClient::packageType::StartCountdown)
	{
		m_gameState = ClientGameState::countdown;
	}
	else if (type == ServerToClient::packageType::LobbySpectators) {
		std::vector<ServerToClient::LobbySpectator> vec;
		receivedPacket >> vec;
		m_lobbySpectators = vec;
	}
	else if (type == ServerToClient::packageType::PlayerData)
	{
		std::vector<PlayerData> vec;
		receivedPacket >> vec;

		handlePlayerData(vec);
	}
	else if (type == ServerToClient::packageType::LobbyList)
	{
		std::vector<NetShared::LobbyInfo> vec;
		receivedPacket >> vec;
		m_lobbies = vec;
	}
	else if (type == ServerToClient::packageType::LobbyId)
	{
		m_gameState = ClientGameState::lobby;

		receivedPacket >> m_lobbyId;
		uint8_t clientType;
		receivedPacket >> clientType;
		m_clientType = (ClientPlayerType)clientType;

		std::string temp = "Joined lobby " + std::to_string(m_lobbyId) + "\n";
		m_chatText.append(temp);
	}
	else if (type == ServerToClient::packageType::MatchmakingInfo)
	{
		receivedPacket >> m_matchmakingInfo;
	}
	else if (type == ServerToClient::packageType::JoinedMatchmaking)
	{
		m_inMatchmaking = true;
	}
	else if (type == ServerToClient::packageType::LeftMatchmaking)
	{
		m_inMatchmaking = false;
	}
	else if (type == ServerToClient::packageType::UpdateGroup)
	{
		receivedPacket >> m_isGroupHost;
		receivedPacket >> m_groupInfo;
		m_inGroup = true;
	}
	else if (type == ServerToClient::packageType::LeaveGroup)
	{
		uint8_t leaveCause;
		receivedPacket >> leaveCause;
		m_groupInfo = NetShared::GroupInfo();
		m_isGroupHost = false;
		m_inGroup = false;
	}
	else if (type == ServerToClient::packageType::ClientTypeTransfer)
	{
		int targetClientId;
		uint8_t clientType; // enum ClientPlayerType
		receivedPacket >> targetClientId;
		receivedPacket >> clientType;

		if (getClientId() == targetClientId)
			m_clientType = (ClientPlayerType)clientType;
	}
	else if (type == ServerToClient::packageType::LobbySettings)
	{
		receivedPacket >> m_lobbySettings;
		m_teams = m_lobbySettings.teams;
	}
	else if (type == ServerToClient::packageType::Chat)
	{
		std::string chat;
		receivedPacket >> chat;
		m_chatText.append(chat);
	}
	else if (type == ServerToClient::packageType::GameOver)
	{
		resetReadySet();
		GameOverEvent e;
		e.dispatch();
	}
	else if (type == ServerToClient::packageType::ScoreBoard)
	{
		resetScoreBoard();
		std::vector<ServerToClient::ScoreBoardEntry> vec;
		receivedPacket >> vec;
		for (size_t i = 0; i < vec.size(); i++)
		{
			m_scoreBoard[i] = vec.at(i);
		}
	}
	else if (type == ServerToClient::packageType::Loaded)
	{
		if (m_gameState != ClientGameState::spectateGame)
			m_gameState = ClientGameState::inGame;
	}
	/*else if (type == ServerToClient::packageType::Dig)
	{
		std::vector<int> vec;
		receivedPacket >> temp;
		receivedPacket >> vec;
		for (int j = 0; j < vec.size(); j++)
		{
			if (vec.at(j) != m_clientId)
			{
				for (int i = 0; i < m_enemies.size(); i++)
				{
					if (m_enemies.at(i).id == vec.at(j))
						m_enemies.at(i).digging = true;
				}
			}
		}

	}*/
	else if (type == ServerToClient::packageType::SpectateLobby)
	{
		receivedPacket >> m_lobbyId;
		receivedPacket >> m_lobbySettings;

		m_teams = m_lobbySettings.teams;

		m_clientType = ClientPlayerType::Spectator;

		sendLobbyMessage(ClientToServer::LobbyMessage::GetHistory);

		m_gameState = ClientGameState::spectateGame;
	}
	else if (type == ServerToClient::packageType::History)
	{
		std::cout << "History\n";
		std::vector<NetShared::MineralDamage> minVec;
		receivedPacket >> minVec;

		for (int i = 0; i < minVec.size(); i++)
			m_receivedMineralDamage.push_back(minVec.at(i));
	}
	else if (type == ServerToClient::packageType::LeaveLobby)
	{
		m_lobbyId = LOBBY_ID_NULL;
		m_readySet.clear();
		m_gameState = ClientGameState::lobbyList;
		m_gameTimeLimit = -1.0f;
	}
	else if (type == ServerToClient::packageType::KillfeedData)
	{
		ServerToClient::Killfeed killfeedEntry;
		receivedPacket >> killfeedEntry;

		UpdateKillfeedEvent event;
		event.murder = std::wstring(killfeedEntry.killer.begin(), killfeedEntry.killer.end());
		event.victim = std::wstring(killfeedEntry.victim.begin(), killfeedEntry.victim.end());
		if (killfeedEntry.damageType == NetShared::DamageType::Dynamite)
			event.weapon = L"bomb.svg";
		else if (killfeedEntry.damageType == NetShared::DamageType::Pickaxe)
			event.weapon = L"pickaxe.svg";
		else if (killfeedEntry.damageType == NetShared::DamageType::Bug)
		{
			event.murder = L"Larry"; // overwrite murderer
			event.weapon = L"bugKill.svg";
		}
		else
			event.weapon = L"crown.svg";
		event.dispatch();
	}
	else if (type == ServerToClient::packageType::ClaimedMineralShard) {
		NetShared::ClaimedMineralShard info;
		receivedPacket >> info;

		// dispatch event
		Event_ClaimedPowerupShard claimEvent;
		claimEvent.clientId_claimer = info.clientId_claimer;
		claimEvent.nrOfMinerals = info.nrOfMinerals;
		claimEvent.dispatch();
	}
	/*else if (type == ServerToClient::packageType::Animation)
	{
		std::vector<NetShared::AnimationEvent> animations;
		receivedPacket >> temp;
		receivedPacket >> animations;

		m_animationMutex->lock();
		for (int i = 0; i < animations.size(); i++)
			m_animationEvents->push_back(animations.at(i));
		m_animationMutex->unlock();
	}*/
	else if (type == ServerToClient::packageType::NotifyPlayerDamage)
	{
		ClientToServer::PlayerDamage damageInfo;
		receivedPacket >> damageInfo;

		PlayerDamagedEvent playerDamagedEvent;
		playerDamagedEvent.damage = damageInfo.dmg;
		playerDamagedEvent.sourceId = damageInfo.damageSourceID;
		playerDamagedEvent.targetId = damageInfo.targetID;
		playerDamagedEvent.damageType = damageInfo.damageType;
		playerDamagedEvent.dispatch();

		if (damageInfo.damageSourceID == getClientId() &&
			damageInfo.damageSourceID != damageInfo.targetID &&
			(damageInfo.damageType == NetShared::DamageType::Dynamite || NetShared::DamageType::Pickaxe))
		{
			RenderHitMarkerEvent hitmark;
			hitmark.weapontype = damageInfo.damageType;
			hitmark.dispatch();
		}

		if (damageInfo.targetID == getClientId() && damageInfo.dmg > 0.0f)
		{
			KnockBackEvent knockBack;
			knockBack.knockback = damageInfo.knockback;
			knockBack.dispatch();
		}
		else if (isHost() && damageInfo.dmg > 0.0f)
		{
			BotKnockBackEvent botKnockBack;
			botKnockBack.botID = damageInfo.targetID;
			botKnockBack.knockback = damageInfo.knockback;
			botKnockBack.dispatch();
		}
	}
	else if (type == ServerToClient::packageType::TerrainDestruction)
	{
		NetShared::TerrainDestruction data;
		receivedPacket >> data;
		Event_TerrainDestruction ev;
		ev.position = data.position;
		ev.radius = data.radius;
		ev.destructionCause = (UINT8)data.destructionCause;
		ev.dispatch();
	}
	else if (type == ServerToClient::packageType::MoveBank)
	{
		int bankId;
		receivedPacket >> bankId;

		CloseDepositStation ev;
		ev.stationId = bankId;
		ev.dispatch();
	}
	else if (type == ServerToClient::packageType::BankInventory)
	{
		ServerToClient::BankInfo bankInfo;
		receivedPacket >> bankInfo;

		DepositInfoEvent event;
		event.stationId = bankInfo.bankId;
		event.stationInventory = bankInfo.bankInventory;
		event.stationCapacity = bankInfo.bankCapacity;
		event.dispatch();
	}
	else if (type == ServerToClient::GeneralBroadcast)
	{
		// read packet
		NetworkID networkID;
		receivedPacket >> networkID;

		// add message to storage
		ObjectMessages* objMessages = nullptr;
		for (size_t i = 0; i < m_objectMessages.size(); i++)
		{
			if (m_objectMessages[i]->m_networkID == networkID)
			{
				objMessages = m_objectMessages[i].get();
				break;
			}
		}
		if (objMessages == nullptr)
		{
			m_objectMessages.push_back(std::make_unique<ObjectMessages>(networkID));
			objMessages = m_objectMessages.back().get();
		}
		objMessages->m_messageQueue.push(std::move(receivedPacket));
	}
	else if (type == ServerToClient::SceneBroadcast)
	{
		// store message
		m_sceneMessageQueue.push(std::move(receivedPacket));
	}
}

void Client::attemptConnection()
{
	if (m_serverIp == 0)
		return;
	//ServerConnection::connect(m_serverIp, SERVER_PORT);
	m_isAttemptingToConnect = true;
}

void Client::disconnect()
{
	ServerConnection::disconnect();
}

bool Client::isAttemptingToConnect() const
{
	return m_isAttemptingToConnect;
}

ClientID Client::getClientId() const
{
	return ServerConnection::getClientId();
}

NetworkID Client::generateNetworkId()
{
	if (m_networkActive)
		return m_netIdGen.allocId();
	else
		return m_netIdGen_local++;
}

void Client::freeNetworkId(NetworkID networkId)
{
	if (m_networkActive)
		m_netIdGen.freeId(networkId);
}

void Client::update(double dt)
{
	if (m_gameState == ClientGameState::disconnected)
		ServerConnection::disconnect();

	ServerConnection::update(dt);

	tick();
}

void Client::tick()
{
	m_timer.update();
	if (m_timer.getTimePassed() > m_nextTick)
	{
		//TODO: Look into potential problems with += m_ticktime instead of using the actual time passed.
		m_nextTick += m_ticktime;

		if (m_lobbyId == LOBBY_ID_NULL)
		{
			sendServerMessage(ClientToServer::ServerMessage::GetLobbyList);
		}

		if (m_gameState == ClientGameState::inGame)
		{
			//--UDP--
			sendClientInfoToServer();
		}
	}
}

void Client::addHealth(float health)
{
	dealDamageToPlayer(getClientId(), -health, getClientId(), NetShared::DamageType::Max, float3(0, 0, 0));
}

void Client::depositMinerals(ClientID cidClaimer, int bankId, int nrOfMinerals)
{
	NetShared::DepositBankScore data;
	data.clientId_claimer = cidClaimer;
	data.bankId = bankId;
	data.score = nrOfMinerals;
	sendLobbyMessage(ClientToServer::LobbyMessage::Deposit, data);

	if (m_gameState == ClientGameState::offline && cidClaimer == getClientId())
		m_playerScoreBank++; // increment bank score if offline
}

bool Client::isScoreBoardEmpty() const
{
	bool isEmpty = true;
	for (size_t i = 0; i < m_scoreBoard.size(); i++)
	{
		if (m_scoreBoard[i].bankedScore > 0 || m_scoreBoard[i].inventoryScore > 0)
		{
			isEmpty = false;
			break;
		}
	}
	return isEmpty;
}

void Client::changecolor(float3 color)
{
	sendLobbyMessage(ClientToServer::LobbyMessage::SetColor, color);
}

void Client::changePlayerName(std::string name)
{
	if (name != "") {
		m_name = name;
		sendServerMessage(ClientToServer::ServerMessage::SetName, m_name);
	}
}

bool Client::isConnected() const
{
	return m_gameState != ClientGameState::disconnected && m_gameState != ClientGameState::offline;
}

bool Client::isHost() const
{
	return m_playerStats.size() > 0 && getClientId() == m_playerStats[0].id;
}

void Client::setLobbySettings(int gameTime, int pointsGoal, int wormCount, int mineralDensity, float mapsize, uint32_t seed, bool teams)
{
	m_lobbySettings.gameTime = gameTime;
	m_lobbySettings.pointsGoal = pointsGoal;
	m_lobbySettings.wormCount = wormCount;
	m_lobbySettings.mineralDensity = mineralDensity;
	m_lobbySettings.mapsize = mapsize;
	m_lobbySettings.seed = seed;
	m_lobbySettings.teams = teams;
}

void Client::startDigAnimation()
{
	sendLobbyMessage(ClientToServer::LobbyMessage::Dig, getClientId());
}

void Client::startGrapple(bool state, float3 pos, float3 dir)
{
	m_grappleData.startGrapple = true;
	m_grappleData.stopGrapple = false;
	m_grappleData.grapplePos = pos;
	m_grappleData.grappleDir = dir;
}

void Client::stopGrapple(bool state)
{
	m_grappleData.startGrapple = false;
	m_grappleData.stopGrapple = true;
	m_grappleData.grapplePos = float3(0, 0, 0);
	m_grappleData.grappleDir = float3(0, 0, 0);
}

const PlayerLoadoutInfo& Client::getPlayerLoadoutInfo() const
{
	return m_playerLoadoutInfo;
}

PlayerLoadoutInfo& Client::getPlayerLoadoutInfo()
{
	return m_playerLoadoutInfo;
}

void Client::setReady(bool status)
{
	sendLobbyMessage<bool>(ClientToServer::LobbyMessage::SetReady, status);
}

void Client::doneLoadingMap()
{
	sendLobbyMessage(ClientToServer::LobbyMessage::Loaded);
}

void Client::resetReadySet()
{
	for (size_t i = 0; i < m_readySet.size(); i++)
	{
		m_readySet.at(i).readyState = false;
	}
	m_matchStartTimer = c_matchStartTimerStartValue;
}

bool Client::updateCountDown(double dt)
{
	if (m_gameState == ClientGameState::countdown)
	{
		m_matchStartTimer -= dt;
		if (m_matchStartTimer <= 0.0)
		{
			if (m_clientType == ClientPlayerType::Player)
				m_gameState = ClientGameState::loadingGame;
			else if (m_clientType == ClientPlayerType::Spectator)
				m_gameState = ClientGameState::spectateGame;
			return true;
		}
		return false;
	}
	else
	{
		//Reset timer
		m_matchStartTimer = c_matchStartTimerStartValue;
		return true;
	}
}

void Client::joinLobby(CLobbyID lobbyId)
{
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		SteamMatchmaking()->JoinLobby(lobbyId);
		ErrorLogger::log("(Client::joinLobby) joining lobby: " + std::to_string(lobbyId.ConvertToUint64()));
	}
	else {
		ErrorLogger::log("(Client::joinLobby) Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}

	/* OLD NETWORKING CODE */
	//sendServerMessage<LobbyID>(ClientToServer::ServerMessage::JoinLobby, id);
}

void Client::spectateLobby(LobbyID id)
{
	/* OLD NETWORKING CODE */
	//sendServerMessage<LobbyID>(ClientToServer::ServerMessage::JoinAsSpectator, id);
}

void Client::leaveLobby()
{
	CLobbyID lobbyId = m_activeLobbyId;
	if (lobbyId.IsValid() && lobbyId.IsLobby()) {
		ErrorLogger::log("(Client::leaveLobby) Leaving lobby: " + std::to_string(lobbyId.ConvertToUint64()));
		SteamMatchmaking()->LeaveLobby(lobbyId);
		lobbyId = k_steamIDNil;
		if (m_gameState == ClientGameState::lobby)
			m_gameState = ClientGameState::lobbyList; // go back to lobby list
	}
	else {
		ErrorLogger::log("(Client::leaveLobby) Lobby Id invalid: " + std::to_string(lobbyId.ConvertToUint64()));
	}

	/* OLD NETWORKING CODE */
	//sendLobbyMessage(ClientToServer::LobbyMessage::LeaveLobby);
}

void Client::createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo, bool autoJoin/*UNUSED*/)
{
	m_activeLobbyCreationInfo = lobbyCreationInfo;
	ELobbyType lobbyType = (lobbyCreationInfo.isPrivate ? ELobbyType::k_ELobbyTypePrivate : ELobbyType::k_ELobbyTypePublic);
	SteamAPICall_t call = SteamMatchmaking()->CreateLobby(lobbyType, (int)lobbyCreationInfo.playerCapacity);

	/* OLD NETWORKING CODE */
	//ServerPacket packet = createServerMessage(ClientToServer::ServerMessage::CreateLobby);
	//packet << autoJoin;
	//packet << lobbyCreationInfo;
	//send(packet);
}

void Client::createGroup()
{
	sendServerMessage(ClientToServer::ServerMessage::CreateGroup);
}

void Client::joinGroup(GroupID groupId)
{
	sendServerMessage<GroupID>(ClientToServer::ServerMessage::JoinGroup, groupId);
}

void Client::leaveGroup()
{
	sendServerMessage(ClientToServer::ServerMessage::LeaveGroup);
}

void Client::followGroup()
{
	sendServerMessage(ClientToServer::ServerMessage::FollowGroup);
}

void Client::joinMatchmaking(MatchmakingSearchInfo info)
{
	sendServerMessage(ClientToServer::ServerMessage::JoinMatchmaking, info);
}

void Client::leaveMatchmaking()
{
	sendServerMessage(ClientToServer::ServerMessage::LeaveMatchmaking);
}