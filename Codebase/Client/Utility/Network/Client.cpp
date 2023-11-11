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

	m_bombDataStream = std::make_shared<std::deque<std::vector<NetShared::PlayerBomb>>>();
	m_allMineralStream = std::make_shared<std::deque<std::vector<NetShared::MineralDropData>>>();
	m_dropEvents = std::make_shared<std::deque<NetShared::PlayerDrop>>();
	m_powerupEvents = std::make_shared<std::deque<NetworkPowerup>>();
	m_powerupBoxEvents = std::make_shared<std::deque<NetworkPowerupBox>>();
	m_decorDestructionEvents = std::make_shared<std::deque<NetworkDecor>>();
}

Client::~Client()
{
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

	std::vector<NetShared::PlayerBomb> activeBombs;
	std::vector<NetShared::MineralDropData> activeMineralShards;
	//Update or create enemy players
	for (int i = 0; i < playerData.size(); i++)
	{
		activeBombs.insert(activeBombs.end(), playerData.at(i).bd.begin(), playerData.at(i).bd.end());
		activeMineralShards.insert(activeMineralShards.end(), playerData.at(i).shards.begin(), playerData.at(i).shards.end());

		if (playerData.at(i).playerId != getClientId())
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

	m_allMineralStream->push_back(activeMineralShards);

	m_bombDataStream->push_back(activeBombs);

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

void Client::sendClientInfoToServer() //UDP
{
	ClientInformation clientInfo;
	clientInfo.lobbyIndex = m_lobbyId;
	clientInfo.clientId = ServerConnection::getClientId();
	clientInfo.color = m_playerColor;
	clientInfo.gd = m_grappleData;
	clientInfo.position = Graphics::getInstance()->getCamera(0).getPosition();
	clientInfo.rotation = Graphics::getInstance()->getCamera(0).getRotation();

	sendLobbyMessage(ClientToServer::LobbyMessage::PlayerData_UDP, clientInfo, false);
}

void Client::dealDamageToPlayer(ClientID id, float dmg, ClientID sourceID, NetShared::DamageType damageType)
{
	if (m_gameState != ClientGameState::offline)
	{
		ClientToServer::PlayerDamage de;
		de.dmg = dmg;
		de.targetID = id;
		de.damageSourceID = sourceID;
		de.damageType = damageType;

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
		if (m_objectMessages[i].m_networkID == networkID)
			return &m_objectMessages[i].m_messageQueue;
	return nullptr;
}

std::queue<DataStream>& Client::getSceneMessageQueue()
{
	return m_sceneMessageQueue;
}

void Client::addScore(int score)
{
	if (m_gameState != ClientGameState::offline)
	{
		sendLobbyMessage(ClientToServer::LobbyMessage::Score, score);
	}
}

void Client::createDrop(float3 pos, int score)
{
	if (m_gameState != ClientGameState::offline)
	{
		NetShared::PlayerDrop de;
		de.active = true;
		de.remove = false;
		de.dropId = generateNetworkId();
		de.sourceId = getClientId();
		de.position = pos;
		de.score = score;

		sendLobbyMessage(ClientToServer::LobbyMessage::Drop, de);
	}
}

void Client::removeDrop(NetworkID id)
{
	if (m_gameState != ClientGameState::offline)
	{
		NetShared::PlayerDrop de;
		de.active = true;
		de.remove = true;
		de.dropId = id;
		de.recieverId = getClientId();

		sendLobbyMessage(ClientToServer::LobbyMessage::Drop, de);
	}
}

void Client::addExplosion(NetShared::Explosion exp)
{
	if (m_gameState != ClientGameState::offline)
	{
		exp.explosionId = getClientId();

		sendLobbyMessage(ClientToServer::LobbyMessage::ExplosionEvent, exp);
	}
}

void Client::respawn()
{
	if (m_gameState != ClientGameState::offline)
	{
		sendLobbyMessage(ClientToServer::LobbyMessage::Respawn);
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

	m_clientMineralStream.clear();

	m_allMineralStream->clear();

	m_playerStats.clear();
	m_enemies.clear();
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
	else if (type == ServerToClient::packageType::Explosion)
	{
		std::vector<NetShared::Explosion> vec;
		receivedPacket >> vec;

		for (int i = 0; i < vec.size(); i++)
		{
			m_explosions.push_back(vec.at(i));
		}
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

		//Check ready state
		bool allReady = true;
		for (size_t i = 0; i < vec.size(); i++)
			allReady &= vec.at(i).readyState;

		if (allReady && vec.size() > 0)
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
		m_gameState = ClientGameState::scoreboard;

		m_clientMineralStream.clear();

		m_allMineralStream->clear();

		m_claimedMineralShards.clear();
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
		m_clientMineralStream.clear();

		m_allMineralStream->clear();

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
		std::vector<NetShared::Explosion> expVec;
		std::vector<NetShared::MineralDamage> minVec;
		receivedPacket >> expVec;
		receivedPacket >> minVec;

		for (int i = 0; i < expVec.size(); i++)
			m_explosions.push_back(expVec.at(i));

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
	else if (type == ServerToClient::packageType::MineralDropStream)
	{
		/*
		std::vector<NetShared::MineralDropData> vec;
			receivedPacket >> temp;
			receivedPacket >> vec;

			m_allMineralDropMutex->lock();
			m_allMineralStream->push_back(vec);
			m_allMineralDropMutex->unlock();
		*/
	}
	else if (type == ServerToClient::packageType::ShardClaimed)
	{
		NetworkID id;
		receivedPacket >> id;

		for (int i = 0; i < m_clientMineralStream.size(); i++)
		{
			if (m_clientMineralStream.at(i)->getDropId() == id)
			{
				m_clientMineralStream.at(i)->markForDeletion();
				m_clientMineralStream.erase(m_clientMineralStream.begin() + i);
				break;
			}
		}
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
			if (m_objectMessages[i].m_networkID == networkID)
			{
				objMessages = &m_objectMessages[i];
				break;
			}
		}
		if (objMessages == nullptr)
		{
			m_objectMessages.push_back(ObjectMessages(networkID));
			objMessages = &m_objectMessages.back();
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
	ServerConnection::connect(m_serverIp, SERVER_PORT, sf::seconds(5));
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
			std::vector<NetShared::PlayerBomb> myBombs;
			for (int i = 0; i < m_clientDynamites.size(); i++)
			{
				if (m_clientDynamites.at(i)->haveExploded())
				{
					m_clientDynamites.erase(m_clientDynamites.begin() + i);
				}
				else
				{
					NetShared::PlayerBomb bomb;
					bomb.bombNetworkId = m_clientDynamites.at(i)->getDynamiteNetworkId();
					bomb.ownerId = m_clientDynamites.at(i)->getOwner();
					bomb.position = m_clientDynamites.at(i)->getPosition();
					bomb.rotation = m_clientDynamites.at(i)->getRotation();
					bomb.exploded = m_clientDynamites.at(i)->haveExploded();
					bomb.scale = m_clientDynamites.at(i)->getScale().x;
					bomb.fuseTime = m_clientDynamites.at(i)->getDetonationTime();
					bomb.cluster = m_clientDynamites.at(i)->isClusterBomb();
					myBombs.push_back(bomb);
				}
			}

			sendLobbyMessage(ClientToServer::LobbyMessage::Bomb, myBombs);

			sendLobbyMessage(ClientToServer::LobbyMessage::Animation, m_currentAnimation);

			if (m_clientMineralStream.size() > 0) //Clean the vector
			{
				for (int i = 0; i < m_clientMineralStream.size(); i++)
				{
					if (m_clientMineralStream.at(i)->isMarkedForDeletion())
					{
						m_clientMineralStream.erase(m_clientMineralStream.begin() + i);
					}
				}
			}

			std::vector<NetShared::MineralDropData> vec;
			for (int i = 0; i < m_clientMineralStream.size(); i++)
			{
				NetShared::MineralDropData shard;
				shard.mineralId = m_clientMineralStream.at(i)->getDropId();
				shard.ownerId = m_clientMineralStream.at(i)->getOwnerId();;
				shard.modelName = m_clientMineralStream.at(i)->getModelName();
				shard.color = m_clientMineralStream.at(i)->getColor();
				shard.position = m_clientMineralStream.at(i)->getPosition();
				shard.rotation = m_clientMineralStream.at(i)->getRotation();

				vec.push_back(shard);
			}

			sendLobbyMessage(ClientToServer::LobbyMessage::MineralDrop, vec);

			//--UDP--
			sendClientInfoToServer();
		}
	}
}

void Client::addHealth(float health)
{
	dealDamageToPlayer(getClientId(), -health, getClientId(), NetShared::DamageType::Max);
}

void Client::depositMinerals(int nrOfMinerals)
{
	sendLobbyMessage(ClientToServer::LobbyMessage::Deposit, nrOfMinerals);

	if (m_gameState == ClientGameState::offline)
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

void Client::addToClientDynamites(std::shared_ptr<Dynamite> d)
{
	if (m_gameState != ClientGameState::offline)
	{
		m_clientDynamites.push_back(d);
	}
}

void Client::addToClientMineralDropStream(std::shared_ptr<MineralShard> m)
{
	if (m_gameState != ClientGameState::offline)
	{
		m_clientMineralStream.push_back(m);
	}
}

bool Client::claimMineralDrop(NetworkID id, int score)
{
	bool canBeClaimed = true;
	for (int i = 0; i < m_claimedMineralShards.size(); i++)
		if (m_claimedMineralShards.at(i) == id)
			canBeClaimed = false;

	if (canBeClaimed)
	{
		LobbyPacket packet = createLobbyMessage(ClientToServer::LobbyMessage::ClaimMineralDrop);
		packet << id;
		packet << score;
		send(packet);

		m_claimedMineralShards.push_back(id);
	}

	return canBeClaimed;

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

void Client::joinLobby(LobbyID id)
{
	sendServerMessage<LobbyID>(ClientToServer::ServerMessage::JoinLobby, id);
}

void Client::spectateLobby(LobbyID id)
{
	sendServerMessage<LobbyID>(ClientToServer::ServerMessage::JoinAsSpectator, id);
}

void Client::leaveLobby()
{
	sendLobbyMessage(ClientToServer::LobbyMessage::LeaveLobby);
}

void Client::createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo, bool autoJoin)
{
	ServerPacket packet = createServerMessage(ClientToServer::ServerMessage::CreateLobby);
	packet << autoJoin;
	packet << lobbyCreationInfo;
	send(packet);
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