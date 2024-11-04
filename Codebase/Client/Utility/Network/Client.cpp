#include "pch.h"
#include "Client.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Controls.h"
#include "Events.h"
#include "Settings.h"
#include "Color.h"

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

void Client::clearReadySet()
{
	for (ServerToClient::ReadySet& readySet : m_readySet)
	{
		readySet.name = L"Open slot";
		readySet.playerId = NULL;
		readySet.readyState = false;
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
	for (PlayerData playerDataItem : playerData)
	{
		if (playerDataItem.playerId == getClientId())
			m_pingTime = playerDataItem.pingTime;

		ServerToClient::ScoreBoardData sbd;
		sbd.name = playerDataItem.playerName;
		sbd.color = playerDataItem.color;
		sbd.ping = (float)playerDataItem.pingTime;
		sbd.inventory = playerDataItem.scoreInventory;
		sbd.bank = playerDataItem.scoreBank;
		sbd.id = playerDataItem.playerId;
		m_playerStats.push_back(sbd);
	}

	//Update or create enemy players
	for (int i = 0; i < playerData.size(); i++)
	{
		bool isLocalHost = playerData.at(i).playerId == getClientId();
		if (isLocalHost)
		{
			m_playerHealth = playerData.at(i).health;
			m_dead = playerData.at(i).dead;
			m_playerScoreInventory = playerData.at(i).scoreInventory;
			m_playerColor = playerData.at(i).color;
			if (!m_teams)
				m_playerScoreBank = playerData.at(i).scoreBank;
			m_placeInVector = i;
		}
		else
		{
			auto found = std::ranges::find(m_enemies, playerData.at(i).playerId, &Enemy::id);
			if (found != m_enemies.end())
				*found = playerData.at(i);
			else
			{
				Enemy e;
				e = playerData.at(i);
				m_enemies.push_back(e);
			}
		}
	}

	//Remove players not in lobby
	auto isNotInLobby = [&playerData](Enemy enemy)
		{
			auto found = std::ranges::find(playerData, enemy.id, &PlayerData::playerId);
			return found == playerData.end();
		};
	std::erase_if(m_enemies, isNotInLobby);
}

bool Client::getPlayerStatsFromID(ClientID serverID, ServerToClient::ScoreBoardData& stats)
{
	auto found = std::ranges::find(m_playerStats, serverID, &ServerToClient::ScoreBoardData::id);
	if (found != m_playerStats.end())
		stats = *found;

	return found != m_playerStats.end();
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
	std::ranges::fill(m_scoreBoard, ServerToClient::ScoreBoardEntry());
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
	ServerToClient::packageType type = static_cast<ServerToClient::packageType>(id);
	switch (type)
	{
	case ServerToClient::packageType::Ping:
	{
		if (m_lobbyId != LOBBY_ID_NULL)
			sendLobbyMessage(ClientToServer::LobbyMessage::Ping);
		break;
	}
	case ServerToClient::packageType::AllocNetworkRangeId:
	{
		NetworkRangeID networkRangeId;
		receivedPacket >> networkRangeId;
		m_netIdGen.initialize(networkRangeId);
		break;
	}
	case ServerToClient::packageType::TimeLimit:
	{
		receivedPacket >> m_gameTimeLimit;
		break;
	}
	case ServerToClient::packageType::Mineral:
	{
		std::vector<NetShared::MineralDamage> vec;
		receivedPacket >> vec;
		std::ranges::copy(vec, std::back_inserter(m_receivedMineralDamage));
		break;
	}
	case ServerToClient::packageType::Drop:
	{
		std::vector<NetShared::PlayerDrop> vec;
		receivedPacket >> vec;
		std::ranges::copy(vec, std::back_inserter(*m_dropEvents));
		break;
	}
	case ServerToClient::packageType::PowerupEvent:
	{
		std::vector<NetworkPowerup> vec;
		receivedPacket >> vec;
		std::ranges::copy(vec, std::back_inserter(*m_powerupEvents));
		break;
	}
	case ServerToClient::packageType::PowerupBoxEvent:
	{
		std::vector<NetworkPowerupBox> vec;
		receivedPacket >> vec;
		std::ranges::copy(vec, std::back_inserter(*m_powerupBoxEvents));
		break;
	}
	case ServerToClient::packageType::DamageDecorEvent:
	{
		std::vector<NetworkDecor> vec;
		receivedPacket >> vec;
		std::ranges::copy(vec, std::back_inserter(*m_decorDestructionEvents));
		break;
	}
	case ServerToClient::packageType::ReadyData:
	{
		std::vector<ServerToClient::ReadySet> vec;
		receivedPacket >> vec;
		m_readySet.clear();
		m_readySet = vec;
		break;
	}
	case ServerToClient::packageType::StartCountdown:
	{
		m_gameState = ClientGameState::countdown;
		break;
	}
	case ServerToClient::packageType::LobbySpectators:
	{
		std::vector<ServerToClient::LobbySpectator> vec;
		receivedPacket >> vec;
		m_lobbySpectators = vec;
		break;
	}
	case ServerToClient::packageType::PlayerData:
	{
		std::vector<PlayerData> vec;
		receivedPacket >> vec;

		handlePlayerData(vec);
		break;
	}
	case ServerToClient::packageType::LobbyList:
	{
		std::vector<NetShared::LobbyInfo> vec;
		receivedPacket >> vec;
		m_lobbies = vec;
		break;
	}
	case ServerToClient::packageType::LobbyId:
	{
		m_gameState = ClientGameState::lobby;

		receivedPacket >> m_lobbyId;
		uint8_t clientType;
		receivedPacket >> clientType;
		m_clientType = (ClientPlayerType)clientType;

		std::string temp = "Joined lobby " + std::to_string(m_lobbyId) + "\n";
		m_chatText.append(temp);
		break;
	}
	case ServerToClient::packageType::MatchmakingInfo:
	{
		receivedPacket >> m_matchmakingInfo;
		break;
	}
	case ServerToClient::packageType::JoinedMatchmaking:
	{
		m_inMatchmaking = true;
		break;
	}
	case ServerToClient::packageType::LeftMatchmaking:
	{
		m_inMatchmaking = false;
		break;
	}
	case ServerToClient::packageType::UpdateGroup:
	{
		receivedPacket >> m_isGroupHost;
		receivedPacket >> m_groupInfo;
		m_inGroup = true;
		break;
	}
	case ServerToClient::packageType::LeaveGroup:
	{
		uint8_t leaveCause;
		receivedPacket >> leaveCause;
		m_groupInfo = NetShared::GroupInfo();
		m_isGroupHost = false;
		m_inGroup = false;
		break;
	}
	case ServerToClient::packageType::ClientTypeTransfer:
	{
		int targetClientId;
		uint8_t clientType; // enum ClientPlayerType
		receivedPacket >> targetClientId;
		receivedPacket >> clientType;

		if (getClientId() == targetClientId)
			m_clientType = (ClientPlayerType)clientType;
		break;
	}
	case ServerToClient::packageType::LobbySettings:
	{
		receivedPacket >> m_lobbySettings;
		m_teams = m_lobbySettings.teams;
		break;
	}
	case ServerToClient::packageType::Chat:
	{
		std::string chat;
		receivedPacket >> chat;
		m_chatText.append(chat);
		break;
	}
	case ServerToClient::packageType::GameOver:
	{
		resetReadySet();
		GameOverEvent e;
		e.dispatch();
		break;
	}
	case ServerToClient::packageType::ScoreBoard:
	{
		resetScoreBoard();
		std::vector<ServerToClient::ScoreBoardEntry> vec;
		receivedPacket >> vec;
		std::ranges::copy(vec, m_scoreBoard.begin());
		break;
	}
	case ServerToClient::packageType::Loaded:
	{
		if (m_gameState != ClientGameState::spectateGame)
			m_gameState = ClientGameState::inGame;
		break;
	}
	/*case ServerToClient::packageType::Dig:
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

		break;
	}*/
	case ServerToClient::packageType::SpectateLobby:
	{
		receivedPacket >> m_lobbyId;
		receivedPacket >> m_lobbySettings;
		m_teams = m_lobbySettings.teams;
		m_clientType = ClientPlayerType::Spectator;
		sendLobbyMessage(ClientToServer::LobbyMessage::GetHistory);
		m_gameState = ClientGameState::spectateGame;
		break;
	}
	case ServerToClient::packageType::History:
	{
		std::cout << "History\n";
		std::vector<NetShared::MineralDamage> minVec;
		receivedPacket >> minVec;
		std::ranges::copy(minVec, std::back_inserter(m_receivedMineralDamage));
		break;
	}
	case ServerToClient::packageType::LeaveLobby:
	{
		m_lobbyId = LOBBY_ID_NULL;
		m_readySet.clear();
		m_gameState = ClientGameState::lobbyList;
		m_gameTimeLimit = -1.0f;
		break;
	}
	case ServerToClient::packageType::KillfeedData:
	{
		ServerToClient::Killfeed killfeedEntry;
		receivedPacket >> killfeedEntry;

		auto& murder = *std::ranges::find(m_playerStats, killfeedEntry.killer, &ServerToClient::ScoreBoardData::id);
		auto& victim = *std::ranges::find(m_playerStats, killfeedEntry.victim, &ServerToClient::ScoreBoardData::id);

		// todo: find how to get actual weapon, not just type.

		UpdateKillfeedEvent event{};
		event.murder = std::wstring(murder.name.begin(), murder.name.end());
		event.victim = std::wstring(victim.name.begin(), victim.name.end());
		event.murderColor = Color{ murder.color, 1.f };
		event.victimColor = Color{ victim.color, 1.f };

		if (getClientId() == killfeedEntry.killer && getClientId() == killfeedEntry.victim)
		{
			event.whoIsPlayer = UpdateKillfeedEvent::WhoIsPlayer::Both;

			// ClientId when larry is attacker is set to the murder victim. For now this is a workaround.
			if (killfeedEntry.damageType == NetShared::DamageType::Bug)
				event.whoIsPlayer = UpdateKillfeedEvent::WhoIsPlayer::Victim;
		}
		else if (killfeedEntry.killer == getClientId())
		{
			event.whoIsPlayer = UpdateKillfeedEvent::WhoIsPlayer::Murderer;
		}
		else if (killfeedEntry.victim == getClientId())
		{
			event.whoIsPlayer = UpdateKillfeedEvent::WhoIsPlayer::Victim;
		}

		if (killfeedEntry.damageType == NetShared::DamageType::Dynamite)
			event.weapon = L"bomb.svg";
		else if (killfeedEntry.damageType == NetShared::DamageType::Pickaxe)
			event.weapon = L"pickaxe.svg";
		else if (killfeedEntry.damageType == NetShared::DamageType::Bug)
		{
			event.murder = L"Larry"; // overwrite murderer
			event.weapon = L"bugKill.svg";
			event.murderColor = Color{ 0xffffff, 1.f };
		}
		else
			event.weapon = L"crown.svg";
		event.dispatch();
		break;
	}
	case ServerToClient::packageType::ClaimedMineralShard:
	{
		NetShared::ClaimedMineralShard info;
		receivedPacket >> info;

		// dispatch event
		Event_ClaimedPowerupShard claimEvent;
		claimEvent.clientId_claimer = info.clientId_claimer;
		claimEvent.nrOfMinerals = info.nrOfMinerals;
		claimEvent.dispatch();
		break;
	}
	/*case ServerToClient::packageType::Animation)
	{
		std::vector<NetShared::AnimationEvent> animations;
		receivedPacket >> temp;
		receivedPacket >> animations;

		m_animationMutex->lock();
		for (int i = 0; i < animations.size(); i++)
			m_animationEvents->push_back(animations.at(i));
		m_animationMutex->unlock();
	}*/
	case ServerToClient::packageType::NotifyPlayerDamage:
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
		break;
	}
	case ServerToClient::packageType::TerrainDestruction:
	{
		NetShared::TerrainDestruction data;
		receivedPacket >> data;
		Event_TerrainDestruction ev;
		ev.position = data.position;
		ev.radius = data.radius;
		ev.destructionCause = (UINT8)data.destructionCause;
		ev.dispatch();
		break;
	}
	case ServerToClient::packageType::MoveBank:
	{
		int bankId;
		receivedPacket >> bankId;

		CloseDepositStation ev;
		ev.stationId = bankId;
		ev.dispatch();
		break;
	}
	case ServerToClient::packageType::BankInventory:
	{
		ServerToClient::BankInfo bankInfo;
		receivedPacket >> bankInfo;

		DepositInfoEvent event;
		event.stationId = bankInfo.bankId;
		event.stationInventory = bankInfo.bankInventory;
		event.stationCapacity = bankInfo.bankCapacity;
		event.dispatch();
	}
	case ServerToClient::GeneralBroadcast:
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
		break;
	}
	case ServerToClient::SceneBroadcast:
	{
		// store message
		m_sceneMessageQueue.push(std::move(receivedPacket));
		break;
	}
	}
}

void Client::attemptConnection()
{
	if (m_serverIp == 0)
		return;
	ServerConnection::connect(m_serverIp, SERVER_PORT);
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
	if (m_gameState == ClientGameState::offline)
		return 1; // if offline, then host player reserves 1
	else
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
	auto isNotEmpty = [](const auto& score) { return score.bankedScore > 0 || score.inventoryScore > 0; };
	return std::ranges::any_of(m_scoreBoard, isNotEmpty);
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