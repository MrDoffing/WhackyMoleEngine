#include "pch.h"
#include "Lobby.h"
#include "Server.h"
#include "Profiler.h"

Lobby::Lobby(std::wstring name, int playerCapacity, bool lockedSettings, bool teams, bool isPrivate, LobbyID lobbyId)
{
	//Players and game
	m_lobbyPlayers = std::make_shared<std::vector<std::shared_ptr<Player>>>();
	m_spectators = std::make_shared<std::vector<std::shared_ptr<Spectator>>>();
	m_game = std::make_shared<Game>(m_lobbyPlayers);

	//Call these functions somewhere else in the future
	m_game->setWinCondition(500);
	m_game->setTimeLimit(600);
	m_game->setTeams(teams);
	m_game->startGame();

	m_lobbySettings.lockedSettings = lockedSettings;
	m_lobbySettings.gameTime = 10;
	m_lobbySettings.pointsGoal = 100;
	m_lobbySettings.mineralDensity = 12;
	m_lobbySettings.hotSpotFrequency = 60;
	m_lobbySettings.powerUpFrequency = 0;
	m_lobbySettings.mapsize = 20.f;
	m_lobbySettings.seed = rand();
	m_lobbySettings.teams = teams;
	m_lobbySettings.playerCapacity = playerCapacity;

	//Lobby info
	m_isPrivate = isPrivate;
	m_lobbyName = name;
	m_lobbyId = lobbyId;

	//Timer
	m_ticktime = 1.0 / SERVER_TICK_RATE;
}

Lobby::~Lobby()
{

}

NetShared::LobbySettings Lobby::getLobbySettings() const
{
	return m_lobbySettings;
}

std::vector<std::string> Lobby::createBotNameList()
{
	std::vector<char> firstLetters = {
		//'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P','Q','R','S','T','U','V','W','X','Y','Z'
		'B','C','D','F','G','H','J','K','L','M','N','P','R','S','T','V','W','Z'
	};
	std::vector<char> middleLetters = {
		//'a','b','c','d','e','f','g','h','i','j','k','l','m','n','o','p','q','r','s','t','u','v','w','x','y','z'
		'b','d','f','g','l','m','n','p','r','s','t','z'
	};
	std::vector<std::string> banList = { // can add inappriopriate names here
		"Larry"
	};
	std::vector<std::string> uniqueNames = {
		"Yrral" // Larry backwards :)
	};
	std::vector<std::string> names;
	names.reserve(firstLetters.size() * middleLetters.size() + uniqueNames.size() - banList.size());
	// generate names from pattern
	for (size_t iF = 0; iF < firstLetters.size(); iF++)
	{
		for (size_t iM = 0; iM < middleLetters.size(); iM++)
		{
			std::string name = firstLetters[iF] + std::string("a") + middleLetters[iM] + middleLetters[iM] + std::string("y");
			// check if in ban list
			bool inBanList = false;
			for (size_t iB = 0; iB < banList.size(); iB++)
			{
				if (banList[iB] == name) {
					inBanList = true;
					break;
				}
			}
			if (!inBanList)
				names.push_back(name);
		}
	}
	// add unique names
	for (size_t i = 0; i < uniqueNames.size(); i++)
		names.push_back(uniqueNames[i]);

	return names;
}

void Lobby::updateGameLogic()
{
	if (!m_inLobby)
	{
		if (!m_inGame)
		{
			bool allLoaded = true;

			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				if (!m_lobbyPlayers->at(i)->getLoaded())
				{
					allLoaded = false;
					break;
				}
			}

			if (allLoaded)
			{
				m_game->setWinCondition(m_lobbySettings.pointsGoal);
				m_game->setTimeLimit(float(m_lobbySettings.gameTime * 60));
				m_game->startGame();
				m_inGame = true;

#if DEV_MODE
				std::cout << "Seed " << m_lobbySettings.seed << std::endl;
				std::cout << "Game time " << m_lobbySettings.gameTime << std::endl;
				std::cout << "Points goal " << m_lobbySettings.pointsGoal << std::endl;
				std::cout << "Worm Count " << m_lobbySettings.wormCount << std::endl;
				std::cout << "Mineral density " << m_lobbySettings.mineralDensity << std::endl;
				std::cout << "Map size " << m_lobbySettings.mapsize << std::endl;
				std::cout << "Hot spots " << m_lobbySettings.hotSpotFrequency << std::endl;
				std::cout << "Power ups " << m_lobbySettings.powerUpFrequency << std::endl;
#endif
				for (int i = 0; i < m_lobbyPlayers->size(); i++)
					m_lobbyPlayers->at(i)->getClient()->getConnection()->send(ServerToClient::packageType::Loaded);
				for (int i = 0; i < m_spectators->size(); i++)
					m_spectators->at(i)->getClient()->getConnection()->send(ServerToClient::packageType::Loaded);
			}
		}

		if (m_inGame) //Dont else this as both if statements can happen
		{
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				m_lobbyPlayers->at(i)->clampHealth();
			}

			if (m_lobbyPlayers->empty())
				m_game->setTimeRemaining(0.0); //Fake game over


			if (m_game->bankUpdated())
				sendBankInfo();

			// Send ID of banks to move
			std::vector<int> movingBanks = m_game->getFullBanks();
			if (movingBanks.size() > 0)
			{
				for (int id : movingBanks)
				{
					DataStream packet;
					packet << ServerToClient::packageType::MoveBank;
					packet << id;

					for (int i = 0; i < m_lobbyPlayers->size(); i++)
						m_lobbyPlayers->at(i)->getClient()->getConnection()->send(packet);
					for (int i = 0; i < m_spectators->size(); i++)
						m_spectators->at(i)->getClient()->getConnection()->send(packet);
				}

				sendBankInfo();
			}

			m_game->update();
		}
	}
}

void Lobby::sendDataToPlayers()
{
	m_powerupTimer.update();
	m_timer.update();
	if (m_timer.getTimePassed() > m_ticktime)
	{
		m_timer.reset();

		//printf(" --- Tick %2i --- \n", m_tickCounter); // DEBUG

		/* Create the TCP packet and pack data. */
		std::list<DataStream> packetList;

		// Chat messages
		std::string chatString;
		size_t nrOfMessages = m_chatMessages.size();
		for (size_t i = 0; i < nrOfMessages; i++)
		{
			chatString.append(m_chatMessages.front());
			chatString.append("\n");
			m_chatMessages.pop_front();
		}
		if (nrOfMessages > 0)
			packetList.push_back(DataStream() << ServerToClient::packageType::Chat << chatString);

		if (m_powerUpEventQueue.size() > 0)
		{
			packetList.push_back(DataStream() << ServerToClient::packageType::PowerupEvent << m_powerUpEventQueue);
			m_powerUpEventQueue.clear();
		}

		if (m_powerupTimer.getTimePassed() > m_lobbySettings.powerUpFrequency && m_inGame && m_lobbySettings.powerUpFrequency != 0)
		{
			m_powerupTimer.reset();

			NetworkPowerupBox box;
			box.networkId = m_powerupCounter++;
			box.dmg = 0;
			box.health = 30;
			if ((int)m_lobbySettings.mapsize > 0)
			{
				box.position = float3((float)(rand() % int(m_lobbySettings.mapsize)), (float)(rand() % int(m_lobbySettings.mapsize)), (float)(rand() % int(m_lobbySettings.mapsize)));
			}
			else
			{
				box.position = float3(0, 0, 0);
				std::cout << "Warning: Lobby Settings Map Size <= 0\n";
			}


			box.type = rand() % (int)PowerupType::LENGTH;
			m_game->addPowerUpBox(box);
			m_powerUpBoxEventQueue.push_back(box);
		}

		if (m_powerUpBoxEventQueue.size() > 0)
		{
			packetList.push_back(DataStream() << ServerToClient::packageType::PowerupBoxEvent << m_powerUpBoxEventQueue);
			m_powerUpBoxEventQueue.clear();
		}

		if (m_decorDestructionEventQueue.size() > 0)
		{
			packetList.push_back(DataStream() << ServerToClient::packageType::DamageDecorEvent << m_decorDestructionEventQueue);
			m_decorDestructionEventQueue.clear();
		}

		if (m_playerDigAnimations.size() > 0)
		{
			packetList.push_back(DataStream() << ServerToClient::packageType::Dig << m_playerDigAnimations);
			m_playerDigAnimations.clear();
		}

		if (m_mineralEventQueue.size() > 0)
		{
			packetList.push_back(DataStream() << ServerToClient::packageType::Mineral << m_mineralEventQueue);
			m_mineralEventQueue.clear();
		}

		/*if (m_animationQueue.size() > 0)
		{
			packet << ServerToClient::packageType::Animation;
			packet << m_animationQueue;
			m_animationQueue.clear();
		}*/

		if (m_dropQueue.size() > 0)
		{
			packetList.push_back(DataStream() << ServerToClient::packageType::Drop << m_dropQueue);
			m_dropQueue.clear();
		}

		{ // player ready data resync
			bool resyncReadySetData = false;
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				std::shared_ptr<Player> player = m_lobbyPlayers->at(i);
				resyncReadySetData |= player->queryResyncReadySetData();
			}
			if (resyncReadySetData) {
				syncPlayerReadyData();
			}
		}

		if (m_tickCounter++ > SERVER_TICK_RATE) // 1 sec has passed
		{
			m_tickCounter = 0;
			// Game Limit
			packetList.push_back(DataStream() << ServerToClient::packageType::TimeLimit << m_game->getTimeRemaining());
			// Ping
			packetList.push_back(DataStream() << ServerToClient::packageType::Ping);
			for (unsigned int i = 0; i < m_lobbyPlayers->size(); i++)
				m_lobbyPlayers->at(i)->setPingSendTime(std::chrono::steady_clock::now());
		}

		while (!m_killfeedQueue.empty())
		{
			packetList.push_back(DataStream() << ServerToClient::packageType::KillfeedData << m_killfeedQueue.front());
			m_killfeedQueue.pop();
		}

		if (m_game->gameOver())
		{
			m_mineralEventHistory.clear();

			std::vector<ServerToClient::ScoreBoardEntry> tempScoreBoard;

			for (int i = 0; i < m_lobbyPlayers->size(); i++)
			{
				std::shared_ptr<Player> player = m_lobbyPlayers->at(i);

				m_lobbyPlayers->at(i)->setReadyStatus(false);
				m_lobbyPlayers->at(i)->setLoaded(false);

				ServerToClient::ScoreBoardEntry tempEntry = player->getScoreboardStats();
				tempScoreBoard.push_back(tempEntry);
			}

			m_inLobby = true;
			m_inGame = false;
			m_game->endGame();
			m_lobbySettings.seed = rand();

			// reset ready status
			for (int i = 0; i < m_lobbyPlayers->size(); i++)
				m_lobbyPlayers->at(i)->setReadyStatus(false);

			packetList.push_back(DataStream() << ServerToClient::packageType::ScoreBoard << tempScoreBoard);
			packetList.push_back(DataStream() << ServerToClient::packageType::GameOver);

		}

		if (m_inLobby)
		{
			// handle queue dequeueing
			while (m_lobbyPlayers->size() < m_lobbySettings.playerCapacity && m_spectators->size() > 0)
			{
				// move spectator to players
				std::shared_ptr<Spectator> spectator = m_spectators->front();
				removeSpectator(spectator->getClient()->getClientId());

				addPlayer(spectator->getClient());

				packetList.push_back(DataStream() << ServerToClient::packageType::ClientTypeTransfer << spectator->getClient()->getClientId() << (uint8_t)ClientPlayerType::Player);
			}

			// lobby settings
			size_t connectedClientsInLobby = m_lobbyPlayers->size() + m_spectators->size();
			if (m_oldLobbySettings != m_lobbySettings || m_oldNumberOfClients != connectedClientsInLobby)
			{
				//m_lobbySettings.nrOfPlayers = (int)m_lobbyPlayers->size();
				packetList.push_back(DataStream() << ServerToClient::packageType::LobbySettings << m_lobbySettings);
				m_oldLobbySettings = m_lobbySettings;
				m_oldNumberOfClients = connectedClientsInLobby;
			}

			attemptStartGame();
		}
		else
		{
			m_oldNumberOfClients = 0;
		}

		/* Playerdata streaming*/
		std::vector<PlayerData> pdVec;
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
		{
			PlayerData pd;
			pd.playerId = m_lobbyPlayers->at(i)->getClient()->getClientId();
			pd.isBot = m_lobbyPlayers->at(i)->isBot();
			pd.positions = m_lobbyPlayers->at(i)->getPos();
			pd.health = m_lobbyPlayers->at(i)->getHealth();
			pd.scoreInventory = m_lobbyPlayers->at(i)->getScoreInInventory();
			pd.scoreBank = m_lobbyPlayers->at(i)->getScoreInBank();
			pd.directions = m_lobbyPlayers->at(i)->getDir();
			pd.rotation = m_lobbyPlayers->at(i)->getRot();
			pd.playerName = m_lobbyPlayers->at(i)->getClient()->getName();
			pd.pingTime = m_lobbyPlayers->at(i)->getPing();
			pd.color = m_lobbyPlayers->at(i)->getColor();
			pd.gd = m_lobbyPlayers->at(i)->getGrappleData();
			pd.anim = m_lobbyPlayers->at(i)->m_currentAnimation;
			pdVec.push_back(pd);
		}

		DataStream udpPacket;
		udpPacket << ServerToClient::packageType::PlayerData;
		udpPacket << pdVec;

		// send tcp/udp data to all players
		for (size_t iPlayer = 0; iPlayer < m_lobbyPlayers->size(); iPlayer++)
		{
			if (m_lobbyPlayers->at(iPlayer)->isBot())
				continue;
			const std::shared_ptr<I_Connection>& conn = m_lobbyPlayers->at(iPlayer)->getClient()->getConnection();
			for (auto& packet : packetList)
				conn->send(packet);
			conn->send(udpPacket, false);
		}
		// send tcp/udp data to all spectators
		for (size_t iSpectator = 0; iSpectator < m_spectators->size(); iSpectator++)
		{
			const std::shared_ptr<I_Connection>& conn = m_spectators->at(iSpectator)->getClient()->getConnection();
			for (auto& packet : packetList)
				conn->send(packet);
			conn->send(udpPacket, false);
		}
	}
}

void Lobby::attemptStartGame()
{
	if (m_lobbyPlayers->size() == 0)
		return;
	if (!m_inLobby)
		return; // can only start game from lobby

	int playerCount = 0;
	int playerReadys = 0;
	for (int i = 0; i < m_lobbyPlayers->size(); i++) {
		bool isBot = m_lobbyPlayers->at(i)->isBot();
		bool isReady = m_lobbyPlayers->at(i)->getReadyStatus();
		if (!isBot) {
			playerCount++;
			if (isReady) {
				playerReadys++;
			}
		}
	}
	bool readyToStart = (playerReadys == playerCount && playerReadys > 0);

	if (readyToStart)
	{
		//Start the match
		m_inLobby = false;
		m_game->startGame();

		// send message to all players to countdown
		DataStream message;
		message << ServerToClient::packageType::StartCountdown;
		sendMessageToAll(message);
	}
}

void Lobby::addPlayer(std::shared_ptr<GameClientConnection> client)
{
	std::shared_ptr<Player> player = std::make_shared<Player>(client);
	player->setPingSendTime(std::chrono::steady_clock::now());
	if (m_game->getTeams())
	{
		// place in team with fewest players
		int teamHeadCount[4] = { 0 };
		int fewestTeam = -1;
		for (size_t iTeam = 0; iTeam < 4; iTeam++)
		{
			float3 teamColor = m_teamColors.m_colorList[iTeam];
			for (size_t iPlayer = 0; iPlayer < m_lobbyPlayers->size(); iPlayer++)
			{
				if (m_lobbyPlayers->at(0)->getColor() == teamColor)
					teamHeadCount[iTeam]++;
			}
			if (fewestTeam == -1 || teamHeadCount[iTeam] < fewestTeam)
				fewestTeam = iTeam;
		}
		player->setColor(m_teamColors.m_colorList[fewestTeam]);
	}
	else
	{
		for (int i = 0; i < m_teamColors.nrOfColors; i++)
		{
			bool exists = false;

			for (int j = 0; j < m_lobbyPlayers->size(); j++)
			{
				if (m_lobbyPlayers->at(j)->getColor() == m_teamColors.m_colorList[i])
					exists = true;
			}

			if (!exists)
			{
				player->setColor(m_teamColors.m_colorList[i]);
				break;
			}
		}
	}

	// place player before bots
	int firstBotIndex = -1;
	for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
	{
		if (m_lobbyPlayers->at(i)->isBot()) {
			firstBotIndex = i;
			break;
		}
	}
	if (firstBotIndex != -1) {
		m_lobbyPlayers->insert(m_lobbyPlayers->begin() + firstBotIndex, player);
	}
	else {
		m_lobbyPlayers->push_back(player);
	}

	/*if (m_lobbyPlayers->size() == 1) {
		for (size_t i = 0; i < 4; i++)
		{
			addBot();
		}
	}*/
}

void Lobby::addSpectator(std::shared_ptr<GameClientConnection> client)
{
	std::shared_ptr<Spectator> spec = std::make_shared<Spectator>(client);

	m_spectators->push_back(spec);
}

bool Lobby::removePlayer(ClientID idToRemove)
{
	bool result = false;
	for (int i = 0; i < m_lobbyPlayers->size(); i++)
	{
		if (m_lobbyPlayers->at(i)->getClient()->getClientId() == idToRemove)
		{
			m_lobbyPlayers->erase(m_lobbyPlayers->begin() + i);
			result = true;
			break;
		}
	}

	return result;
}

bool Lobby::removeSpectator(ClientID idToRemove)
{
	bool result = false;
	for (int i = 0; i < m_spectators->size(); i++)
	{
		if (m_spectators->at(i)->getClient()->getClientId() == idToRemove)
		{
			m_spectators->erase(m_spectators->begin() + i);
			result = true;
			break;
		}
	}

	return result;
}

void Lobby::sendMessageToPlayers(DataStream& message, bool reliable)
{
	for (size_t iPlayer = 0; iPlayer < m_lobbyPlayers->size(); iPlayer++)
	{
		const std::shared_ptr<I_Connection>& conn = m_lobbyPlayers->at(iPlayer)->getClient()->getConnection();
		conn->send(message, reliable);
	}
}

void Lobby::sendMessageToSpectators(DataStream& message, bool reliable)
{
	for (size_t iSpectator = 0; iSpectator < m_spectators->size(); iSpectator++)
	{
		const std::shared_ptr<I_Connection>& conn = m_spectators->at(iSpectator)->getClient()->getConnection();
		conn->send(message, reliable);
	}
}

void Lobby::sendMessageToAll(DataStream& message, bool reliable)
{
	sendMessageToPlayers(message, reliable);
	sendMessageToSpectators(message, reliable);
}

void Lobby::sendBankInfo()
{
	std::vector<ServerBank> banks = m_game->getBanks();

	for (int i = 0; i < banks.size(); i++)
	{
		if (banks.at(i).updated)
		{
			DataStream packet;
			packet << ServerToClient::packageType::BankInventory;

			ServerToClient::BankInfo bankInfo;
			bankInfo.bankId = banks.at(i).id;
			bankInfo.bankInventory = banks.at(i).inventory;
			bankInfo.bankCapacity = banks.at(i).capacity;
			packet << bankInfo;

			for (int i = 0; i < m_lobbyPlayers->size(); i++)
				m_lobbyPlayers->at(i)->getClient()->getConnection()->send(packet);
			for (int i = 0; i < m_spectators->size(); i++)
				m_spectators->at(i)->getClient()->getConnection()->send(packet);
		}
	}
}

void Lobby::syncSpectatorData()
{
	std::vector<ServerToClient::LobbySpectator> vec_spectators;
	vec_spectators.reserve(m_spectators->size());
	for (size_t i = 0; i < m_spectators->size(); i++)
		vec_spectators.push_back(ServerToClient::LobbySpectator(m_spectators->at(i)->getClient()->getClientId(), m_spectators->at(i)->getClient()->getWideName()));
	// send message
	DataStream data;
	data << ServerToClient::packageType::LobbySpectators << vec_spectators;
	sendMessageToAll(data);
}

void Lobby::syncPlayerReadyData()
{
	std::vector<ServerToClient::ReadySet> vec;
	for (int i = 0; i < m_lobbyPlayers->size(); i++)
		vec.push_back(ServerToClient::ReadySet(m_lobbyPlayers->at(i)->getClient()->getClientId(), m_lobbyPlayers->at(i)->getReadyStatus(), m_lobbyPlayers->at(i)->getClient()->getWideName(), m_lobbyPlayers->at(i)->getColor()));

	DataStream data;
	data << ServerToClient::packageType::ReadyData << vec;
	sendMessageToAll(data);
}

void Lobby::addBot()
{
	std::shared_ptr<ClientConnection> newConnection = std::make_shared<ClientConnection>(CSteamID(), k_HSteamNetConnection_Invalid);
	ClientID clientId_bot = newConnection->getClientId();
	std::shared_ptr<GameClientConnection> newGameClient = std::make_shared<GameClientConnection>(newConnection);
	// set random name
	newGameClient->setName(getRandomBotName());
	// connect to lobby
	if (connect(newGameClient)) {
		removeSpectator(clientId_bot); // bot not allowed to be a spectator!
		std::shared_ptr<Player> newBot = getPlayer(clientId_bot);
		if (newBot.get()) {
			newBot->setBot(true);
		}
	}
	syncPlayerReadyData();
	syncSpectatorData();
}

std::string Lobby::getRandomBotName() const
{
	size_t nrOfBots = getNrOfPlayers() - getNrOfRealPlayers();
	std::string retName = "BOT" + std::to_string(nrOfBots); // default name if failed finding name
	std::vector<std::string> botNames = m_botNames;
	while (botNames.size() > 0)
	{
		size_t randIdx = rand() % botNames.size(); // random index in list
		std::string name = botNames[randIdx];
		bool found = false;
		for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
		{
			if (m_lobbyPlayers->at(i)->isBot() && name == m_lobbyPlayers->at(i)->getClient()->getName()) {
				found = true;
				break;
			}
		}
		if (!found) {
			// name not taken, use it
			retName = name;
			break;
		}
		else {
			// name already taken
			botNames.erase(botNames.begin() + randIdx); // remove name from list.
		}
	}
	return retName;
}

bool Lobby::connect(std::shared_ptr<GameClientConnection> client)
{
	if (client == nullptr)
		return false;
	if (client->getConnectedLobbyId() != LOBBY_ID_NULL) {
		std::cout << "Warning: Client " << client->getClientId() << " is already in a lobby!" << std::endl;
		return false;
	}
	std::shared_ptr<I_Connection> clientConnection = client->getConnection();
	if (clientConnection.get() == nullptr)
		return false;

	if (m_inGame) {

		return false; // spectator is not allowed

		//// join as spectator
		//addSpectator(client);

		//std::cout << client->getName() << " (" << client->getClientId() << ") " << "has started spectating lobby " << getID() << std::endl;

		//DataStream packet = clientConnection->createMessage(ServerToClient::packageType::SpectateLobby);
		//packet << getID();
		//packet << getLobbySettings();
		//clientConnection->send(packet);
	}
	else {
		// in lobby
		if (isFull()) {
			// join as spectator
			addSpectator(client);

			std::cout << client->getName() << " (" << client->getClientId() << ") " << "has been transfered to lobby " << getID() << " as spectator" << std::endl;

			// notify client
			DataStream packet = clientConnection->createMessage(ServerToClient::packageType::LobbyId);
			packet << getID();
			packet << (uint8_t)ClientPlayerType::Spectator;
			clientConnection->send(packet);
		}
		else {
			// join as player
			addPlayer(client);

			std::cout << client->getName() << " (" << client->getClientId() << ") " << "has been transfered to lobby " << getID() << std::endl;

			// notify client
			DataStream packet = clientConnection->createMessage(ServerToClient::packageType::LobbyId);
			packet << getID();
			packet << (uint8_t)ClientPlayerType::Player;
			clientConnection->send(packet);
		}
	}
	client->setConnectedLobbyId(getID());

	syncPlayerReadyData();
	syncSpectatorData();

	return true;
}

bool Lobby::connect(std::shared_ptr<ClientGroup> group)
{
	if (group == nullptr)
		return false;
	if (group->getConnectedLobbyId() != LOBBY_ID_NULL) {
		std::cout << "Warning: Group " << group->getId() << " is already in a lobby!" << std::endl;
		return false;
	}

	for (size_t i = 0; i < group->getClients().size(); i++)
		connect(group->getClients()[i]);
	m_groups.push_back(group);
	group->setConnectedLobbyId(getID());
	group->setStatus(m_inLobby ? NetShared::GroupStatus::InLobby : NetShared::GroupStatus::InGame);
	std::cout << "Connecing group " << group->getId() << " to lobby " << getID() << std::endl;
	return true;
}

bool Lobby::disconnect(std::shared_ptr<GameClientConnection> client)
{
	if (client == nullptr)
		return false;

	bool removed = false;
	removed |= removePlayer(client->getConnection()->getClientId());
	removed |= removeSpectator(client->getConnection()->getClientId());
	if (removed) {
		client->getConnection()->send(ServerToClient::packageType::LeaveLobby);

		client->setConnectedLobbyId(LOBBY_ID_NULL);

		m_timer_empty.reset();

		std::cout << "Disconnected client " << client->getConnection()->getClientId() << " from lobby " << getID() << std::endl;

		syncPlayerReadyData();
		syncSpectatorData();
	}
	else
		std::cout << "Warning: Failed disconnecting client " << client->getConnection()->getClientId() << " from lobby " << getID() << std::endl;
	return removed;
}

bool Lobby::disconnect(std::shared_ptr<ClientGroup> group)
{
	if (group == nullptr)
		return false;

	// find group
	int idx = -1;
	for (size_t i = 0; i < m_groups.size(); i++)
	{
		if (m_groups[i] == group) {
			idx = (int)i;
			break;
		}
	}
	if (idx != -1) {
		for (size_t i = 0; i < group->getClients().size(); i++)
			disconnect(group->getClients()[i]);
		group->setStatus(NetShared::GroupStatus::Idling); // returns to lobby
		group->setConnectedLobbyId(LOBBY_ID_NULL);
		m_groups.erase(m_groups.begin() + idx);
		std::cout << "Disconnected group " << group->getId() << " from lobby " << getID() << std::endl;
		return true;
	}
	std::cout << "Warning: Didnt find group " << group->getId() << " in lobby " << getID() << std::endl;
	return false; // didnt find group
}

void Lobby::endGame()
{
	m_game->setTimeRemaining(0.0);
}

void Lobby::onMessage(const std::shared_ptr<I_Connection>& clientConnection, DataStream receivedPacket)
{
	int intType;
	receivedPacket >> intType;
	ClientToServer::LobbyMessage type = (ClientToServer::LobbyMessage)intType;
	ClientID cid = clientConnection->getClientId();

	//Who the packet comes from
	std::shared_ptr<GameClientConnection> client = getClient(cid);
	if (client.get() == nullptr)
		return; // client doesnt exist in lobby, ignore message
	std::shared_ptr<Player> player = getPlayer(cid); // might be nullptr (can be spectator)
	std::shared_ptr<ClientGroup> group;
	if (client != nullptr)
		group = getGroup(client->getConnectedGroupId());
	bool isInGroup = (group != nullptr);
	bool hasGroupAuthority = (isInGroup && group->getHost() == client);

	//printf("Received Enum: %i\n", type); // DEBUG
	if (type == ClientToServer::LobbyMessage::Chat)
	{
		std::string chatMsg;
		receivedPacket >> chatMsg;

		if (chatMsg != "")
		{
			m_chatMessages.push_back(chatMsg);
		}
	}
	else if (type == ClientToServer::LobbyMessage::Damage)
	{
		ClientToServer::PlayerDamage damageInfo;
		receivedPacket >> damageInfo;
		std::shared_ptr<Player> targetPlayer = getPlayer(damageInfo.targetID);
		if (targetPlayer->getHealth() > 0)
		{
			if (targetPlayer->takeDamage(damageInfo.dmg))
			{
				std::shared_ptr<Player> sourcePlayer = getPlayer(damageInfo.damageSourceID);
				if (sourcePlayer.get()) {
					//Target died, add a event for the kill feed
					m_killfeedQueue.push(ServerToClient::Killfeed(sourcePlayer->getClient()->getName(), targetPlayer->getClient()->getName(), damageInfo.damageType, targetPlayer->getScoreInInventory()));
					// update scoreboard death
					targetPlayer->addScoreToDeath(1);
					// update scoreboard kill
					if (targetPlayer->getClient()->getClientId() != sourcePlayer->getClient()->getClientId()) // if killed by another player (suicide doesnt count)
						sourcePlayer->addScoreToKill(1);
				}
			}
			// notify about damage (to all players)
			for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
			{
				m_lobbyPlayers->at(i)->getClient()->getConnection()->send(ServerToClient::packageType::NotifyPlayerDamage, damageInfo);
			}
		}
	}
	else if (type == ClientToServer::LobbyMessage::Deposit)
	{
		NetShared::DepositBankScore data;
		receivedPacket >> data;
		std::shared_ptr<Player> targetPlayer = getPlayer(data.clientId_claimer);
		if (targetPlayer.get())
			targetPlayer->addScoreToBank(data.score);

		m_game->addToBank(data.bankId, data.score);
	}
	else if (type == ClientToServer::LobbyMessage::Dig)
	{
		int id;
		receivedPacket >> id;
		m_playerDigAnimations.push_back(id);
	}
	else if (type == ClientToServer::LobbyMessage::Respawn)
	{
		ClientID targetClientId;
		receivedPacket >> targetClientId;
		std::shared_ptr<Player> targetPlayer = getPlayer(targetClientId);
		if (targetPlayer.get())
			targetPlayer->respawn();
	}
	else if (type == ClientToServer::LobbyMessage::Drop)
	{
		NetShared::PlayerDrop drop;
		receivedPacket >> drop;

		if (drop.active)
		{
			if (!drop.remove)
			{
				m_game->createDrop(drop);
			}
			else
			{
				m_game->removeDrop(drop);
			}

			m_dropQueue.push_back(drop);
		}
	}
	else if (type == ClientToServer::LobbyMessage::ClaimedMineralShard) {
		NetShared::ClaimedMineralShard info;
		receivedPacket >> info;

		std::shared_ptr<Player> targetPlayer = getPlayer(info.clientId_claimer);
		if (targetPlayer.get()) {
			targetPlayer->addScoreToInventory(info.nrOfMinerals);

			// send message to all
			DataStream msg;
			msg << ServerToClient::packageType::ClaimedMineralShard;
			msg << info; // resend copy of info
			sendMessageToAll(msg);
		}
	}
	else if (type == ClientToServer::LobbyMessage::Mineral)
	{
		NetShared::MineralDamage mineral;
		receivedPacket >> mineral;
		m_mineralEventQueue.push_back(mineral);
		m_mineralEventHistory.push_back(mineral);
	}
	else if (type == ClientToServer::LobbyMessage::Ping)
	{
		receivePing(cid);
	}
	else if (type == ClientToServer::LobbyMessage::Loaded)
	{
		if (player.get()) {
			std::cout << "Player " << player->getClient()->getName() << " (" << cid << ") has loaded" << std::endl;
			player->setLoaded(true);
		}
	}
	else if (type == ClientToServer::LobbyMessage::Score)
	{
		NetShared::ClaimedBagScore data;
		receivedPacket >> data;
		std::shared_ptr<Player> targetPlayer = getPlayer(data.clientId_claimer);
		if (targetPlayer.get()) {
			targetPlayer->addScoreToInventory(data.score);
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetColor)
	{
		float3 color;
		receivedPacket >> color;

		std::cout << "Request to change color from client: " << cid << ". New color: (" << color.x << ", " << color.y << ", " << color.z << ")." << std::endl;
		if (player == nullptr) {
			std::cout << "Client is a spectator! Not allowed to change color.\n" << std::endl;
		}
		else {

			bool inUse = false;
			for (int i = 0; i < m_lobbyPlayers->size(); i++)
			{
				if (m_lobbyPlayers->at(i)->getColor() == color)
					inUse = true;
			}

			if (!inUse || m_lobbySettings.teams)
				player->setColor(color);
			else
				std::cout << "Unable to change color! Already in use.\n" << std::endl;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetReady)
	{
		bool status;
		receivedPacket >> status;
		player->setReadyStatus(status);
	}
	else if (type == ClientToServer::LobbyMessage::LeaveLobby)
	{
		if (isInGroup) {
			if (hasGroupAuthority) {
				std::cout << "Request from group " << group->getId() << " to leave lobby " << getID() << std::endl;
				// group request
				disconnect(group);
			}
			else {
				std::cout << "Request from client " << group->getId() << " in group " << group->getId() << " to leave lobby " << getID() << std::endl;
				// player request
				group->disconnect(client, NetShared::LeaveGroupCause::Voluntary); // disconnect from group
				disconnect(client); // disconnect from lobby
			}
		}
		else {
			std::cout << "Request from client " << cid << " to leave lobby " << getID() << std::endl;
			// player request
			disconnect(client);
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetGameTime)
	{
		int newGameTime;
		receivedPacket >> newGameTime;
		if (newGameTime != -1)
		{
			m_lobbySettings.gameTime = newGameTime;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetPointsToWin)
	{
		int newPointsToWin;
		receivedPacket >> newPointsToWin;
		if (newPointsToWin != -1)
		{
			m_lobbySettings.pointsGoal = newPointsToWin;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetWormCount)
	{
		int newWormCount;
		receivedPacket >> newWormCount;
		if (newWormCount != -1)
			m_lobbySettings.wormCount = newWormCount;
	}
	else if (type == ClientToServer::LobbyMessage::SetMineralDensity)
	{
		int newMineralDensity;
		receivedPacket >> newMineralDensity;
		if (newMineralDensity != -1)
		{
			m_lobbySettings.mineralDensity = newMineralDensity;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetMapSize)
	{
		float newMapSize;
		receivedPacket >> newMapSize;

		if (newMapSize != -1.f)
		{
			m_lobbySettings.mapsize = newMapSize;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetHotSpotFrequency)
	{
		int newHotSpotFrequency;
		receivedPacket >> newHotSpotFrequency;

		if (newHotSpotFrequency != -1)
		{
			m_lobbySettings.hotSpotFrequency = newHotSpotFrequency;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetPowerUpFrequency)
	{
		int newPowerUpFrequency;
		receivedPacket >> newPowerUpFrequency;

		if (newPowerUpFrequency != -1)
		{
			m_lobbySettings.powerUpFrequency = newPowerUpFrequency;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetSeed)
	{
		//Currently not in use
		int newSeed;
		receivedPacket >> newSeed;
		if (newSeed != -1)
		{
			m_lobbySettings.seed = newSeed;
		}
	}
	else if (type == ClientToServer::LobbyMessage::SetTeams)
	{
		bool b;
		receivedPacket >> b;
		m_lobbySettings.teams = b;
		m_game->setTeams(b);
	}
	else if (type == ClientToServer::LobbyMessage::GetHistory)
	{
		std::shared_ptr<Spectator> spectator = getSpectator(cid);
		if (spectator.get()) {
			DataStream packet = spectator->getClient()->getConnection()->createMessage(ServerToClient::packageType::History);
			packet << m_mineralEventHistory;
			spectator->getClient()->getConnection()->send(packet);
		}
	}
	else if (type == ClientToServer::LobbyMessage::AddBot)
	{
		addBot();
	}
	else if (type == ClientToServer::LobbyMessage::PowerUpEvent)
	{
		NetworkPowerup p;
		receivedPacket >> p;

		switch (p.messageType)
		{
		case NetworkPowerup::MessageType::Spawn:
			// will not be sent from clients
			break;
		case NetworkPowerup::MessageType::Claim:
			if (m_game->removePowerup(p))
				m_powerUpEventQueue.push_back(p);
			break;
		case NetworkPowerup::MessageType::Activate:
			m_powerUpEventQueue.push_back(p);
			break;
		}
	}
	else if (type == ClientToServer::LobbyMessage::DamagePowerupBox)
	{
		NetworkPowerupBox p;
		receivedPacket >> p;
		m_powerUpBoxEventQueue.push_back(p);

		if (m_game->damagePowerupBox(p)) // True if it was destroyed
		{
			NetworkPowerup pow;
			pow.claimId = CLIENT_ID_NULL;
			pow.networkId = m_powerupCounter++;
			pow.position = p.position;
			pow.type = p.type;
			pow.messageType = NetworkPowerup::MessageType::Spawn;

			m_game->addPowerUp(pow);
			m_powerUpEventQueue.push_back(pow);
		}
	}
	else if (type == ClientToServer::LobbyMessage::DamageDecor)
	{
		NetworkDecor d;

		receivedPacket >> d;
		m_decorDestructionEventQueue.push_back(d);
	}
	else if (type == ClientToServer::LobbyMessage::PlayerData_UDP) {
		ClientInformation clientInfo;
		receivedPacket >> clientInfo;
		std::shared_ptr<Player> targetPlayer = getPlayer(clientInfo.clientId);
		if (targetPlayer.get()) {
			targetPlayer->setPos(clientInfo.position);
			targetPlayer->setRot(clientInfo.rotation);
			targetPlayer->startGrapple(clientInfo.gd.startGrapple, clientInfo.gd.grapplePos, clientInfo.gd.grappleDir);
			targetPlayer->stopGrapple(clientInfo.gd.stopGrapple);
			targetPlayer->m_currentAnimation = clientInfo.animation;
		}
	}
	else if (type == ClientToServer::LobbyMessage::TerrainDestruction) {
		NetShared::TerrainDestruction data;
		receivedPacket >> data;
		DataStream packet;
		packet << ServerToClient::packageType::TerrainDestruction;
		packet << data;
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
		{
			if (m_lobbyPlayers->at(i)->getClient()->getClientId() != cid) // send to everyone except sender
				m_lobbyPlayers->at(i)->getClient()->getConnection()->send(packet);
		}
		for (int i = 0; i < m_spectators->size(); i++)
		{
			if (m_spectators->at(i)->getClient()->getClientId() != cid) // send to everyone except sender
				m_spectators->at(i)->getClient()->getConnection()->send(packet);
		}
	}
	else if (type == ClientToServer::LobbyMessage::GeneralBroadcast)
	{
		DataStream packetToSend;
		packetToSend << ServerToClient::packageType::GeneralBroadcast;
		const char* dataPtr = (const char*)receivedPacket.getDataPtr();
		dataPtr += receivedPacket.getReadCount(); // offset to remaining data
		size_t remainingPacketSize = receivedPacket.getDataSize() - receivedPacket.getReadCount();
		packetToSend.append(dataPtr, remainingPacketSize);
		// Broadcast
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
		{
			if (m_lobbyPlayers->at(i)->getClient()->getClientId() != cid) // send to everyone except sender
				m_lobbyPlayers->at(i)->getClient()->getConnection()->send(packetToSend);
		}
	}
	else if (type == ClientToServer::LobbyMessage::SceneBroadcast)
	{
		DataStream packetToSend;
		packetToSend << ServerToClient::packageType::SceneBroadcast;
		const char* dataPtr = (const char*)receivedPacket.getDataPtr();
		dataPtr += receivedPacket.getReadCount(); // offset to remaining data
		size_t remainingPacketSize = receivedPacket.getDataSize() - receivedPacket.getReadCount();
		packetToSend.append(dataPtr, remainingPacketSize);
		// Broadcast
		for (int i = 0; i < m_lobbyPlayers->size(); i++)
		{
			if (m_lobbyPlayers->at(i)->getClient()->getClientId() != cid) // send to everyone except sender
				m_lobbyPlayers->at(i)->getClient()->getConnection()->send(packetToSend);
		}
	}
	else
	{
		std::cout << "(Lobby) Unknown enum: " << static_cast<int>(type) << std::endl;
	}
}

void Lobby::disconnectAll()
{
	for (int i = (int)m_groups.size() - 1; i >= 0; i--)
		disconnect(m_groups[i]);
	for (int i = (int)m_lobbyPlayers->size() - 1; i >= 0; i--)
		disconnect(m_lobbyPlayers->at(i)->getClient());
	for (int i = (int)m_spectators->size() - 1; i >= 0; i--)
		disconnect(m_spectators->at(i)->getClient());
}

std::shared_ptr<ClientGroup> Lobby::getGroup(GroupID gid)
{
	if (gid != GROUP_ID_NULL) {
		for (size_t i = 0; i < m_groups.size(); i++)
		{
			if (m_groups[i]->getId() == gid)
				return m_groups[i];
		}
	}
	return std::shared_ptr<ClientGroup>();
}

void Lobby::run()
{
	if (getNrOfRealPlayers() == 0)
		m_timer_empty.update();

	Profiler::start("updateGameLogic");
	updateGameLogic();
	Profiler::stop();

	Profiler::start("sendDataToPlayers");
	sendDataToPlayers();
	Profiler::stop();
}

double Lobby::getTimeEmpty() const
{
	return m_timer_empty.getTimePassed();
}

std::shared_ptr<Player> Lobby::getPlayer(ClientID id) const
{
	std::shared_ptr<Player> player;
	for (int i = 0; i < m_lobbyPlayers->size(); i++)
	{
		if (m_lobbyPlayers->at(i)->getClient()->getConnection()->getClientId() == id)
		{
			player = m_lobbyPlayers->at(i);
		}
	}

	return player;
}

std::shared_ptr<Player> Lobby::getPlayerByIndex(size_t index) const
{
	if (index >= 0 && index < m_lobbyPlayers->size())
	{
		return m_lobbyPlayers->at(index);
	}
	else
	{
		return nullptr;
	}
}

std::shared_ptr<Spectator> Lobby::getSpectator(ClientID id) const
{
	std::shared_ptr<Spectator> spectator;
	for (int i = 0; i < m_spectators->size(); i++)
	{
		if (m_spectators->at(i)->getClient()->getConnection()->getClientId() == id)
		{
			spectator = m_spectators->at(i);
		}
	}

	return spectator;
}

std::shared_ptr<GameClientConnection> Lobby::getClient(ClientID id) const
{
	std::shared_ptr<Player> player = getPlayer(id);
	if (player.get())
		return player->getClient();

	std::shared_ptr<Spectator> spectator = getSpectator(id);
	if (spectator.get())
		return spectator->getClient();

	printf("(Lobby::getClient) Warning: didnt find id\n");
	return std::shared_ptr<GameClientConnection>();
}

LobbyID Lobby::getID() const
{
	return m_lobbyId;
}

uint32_t Lobby::getSeed() const
{
	return m_lobbySettings.seed;
}

size_t Lobby::getNrOfRealPlayers() const
{
	size_t count = 0;
	for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
	{
		if (!m_lobbyPlayers->at(i)->isBot())
			count++;
	}
	return count;
}

size_t Lobby::getNrOfPlayers() const
{
	return m_lobbyPlayers->size();
}

size_t Lobby::getNrOfSpectators() const
{
	return m_spectators->size();
}

const NetShared::LobbySettings& Lobby::getSettings() const
{
	return m_lobbySettings;
}

std::wstring Lobby::getName() const
{
	return m_lobbyName;
}

bool Lobby::isPrivate() const
{
	return m_isPrivate;
}

bool Lobby::inLobby() const
{
	return m_inLobby;
}

bool Lobby::clearPlayerList()
{
	bool result = false;

	if (!m_game->isActive())
	{
		m_lobbyPlayers->clear();
		result = true;
	}

	return result;
}

void Lobby::receivePing(ClientID clientId)
{
	//Set time of ping return
	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

	//Get player who returend ping and set ping time
	std::shared_ptr<Player> player = getPlayer(clientId);
	if (player.get()) {
		std::chrono::duration<double, std::milli> pingTime = now - player->getPingSendTime();
		player->setPing(pingTime.count());
	}
}

bool Lobby::joinable()
{
	bool joinable = false;
	if (m_inLobby && !m_inGame && m_lobbyPlayers->size() < m_lobbySettings.playerCapacity)
	{
		joinable = true;
	}
	return joinable;
}

bool Lobby::isFull() const
{
	return m_lobbyPlayers->size() >= m_lobbySettings.playerCapacity;
}
