#include "pch.h"
#include "Server.h"
#include "Profiler.h"

Server::Server()
{
	//m_alive = true;

	//sf::Socket::Status listeningStatus = m_receiverListenSocket.listen(SERVER_PORT);
	//if (listeningStatus != sf::Socket::Done)
	//{
	//	std::cout << "error listening: " << listeningStatus << std::endl;
	//	m_alive = false;
	//}
	//listeningStatus = m_senderListenSocket.listen(SERVER_PORT + 1);
	//if (listeningStatus != sf::Socket::Done)
	//{
	//	std::cout << "error listening: " << listeningStatus << std::endl;
	//	m_alive = false;
	//}

	//m_receiverListenSocket.setBlocking(false);
	////m_senderListenSocket.setBlocking(false);

	//m_udpSocket = std::make_shared<sf::UdpSocket>();
	//m_udpSocket->setBlocking(true);
	//m_udpSocket->bind(SERVER_PORT);

	//m_udpSelector.add(*m_udpSocket);
}

Server::~Server()
{
	//m_alive = false;

	//m_udpSelector.clear();

	ThreadPool::getInstance()->WaitForAll();
	//m_udpThread->join();
	//m_udpThread.reset();
	disconnectAll();
	//m_receiverListenSocket.close();
	//m_senderListenSocket.close();
	//m_udpSocket->unbind();
}

//void Server::handlePackageDeque()
//{
//	size_t nrOfPackages = m_receivedMessages.size();
//	for (size_t i = 0; i < nrOfPackages; i++)
//	{
//		//We know that all messages here are for the server
//		handlePackage(m_receivedMessages.front());
//
//		m_receiveMutex.lock();
//		m_receivedMessages.pop_front();
//		m_receiveMutex.unlock();
//	}
//}

//void Server::handlePackage(ClientToServer::CSM csm)
//{
//	ClientToServer::packageType type;
//
//	if (csm.packet >> type)
//	{
//		std::shared_ptr<GameClientConnection> client = getClient(csm.header.clientId);
//		std::shared_ptr<ClientGroup> group = getGroup(client != nullptr ? client->getConnectedGroupId() : -1);
//		bool isInGroup = (group != nullptr);
//		bool hasGroupAuthority = (isInGroup && group->getHost() == client);
//
//		if (type == ClientToServer::packageType::JoinLobby)
//		{
//			int lobbyId;
//			csm.packet >> lobbyId;
//
//			handleJoinRequest(client, lobbyId);
//		}
//		else if (type == ClientToServer::packageType::JoinAsSpectator)
//		{
//			int lobbyId;
//			csm.packet >> lobbyId;
//
//			std::cout << "Request from client: " << csm.header.clientId << " to spectate lobby " << lobbyId << std::endl;
//
//			if (client != nullptr)
//			{
//				std::shared_ptr<Lobby> lobby = getLobby(lobbyId);
//				if (lobby != nullptr) {
//					if (hasGroupAuthority) {
//						// group request
//						lobby->connect(group);
//					}
//					else {
//						// player request
//						lobby->connect(client);
//					}
//				}
//			}
//			else
//			{
//				std::cout << "Error finding client in handlePackage" << std::endl;
//			}
//		}
//		else if (type == ClientToServer::packageType::CreateLobby) {
//			bool autoJoin;
//			csm.packet >> autoJoin;
//			NetShared::LobbyCreationInfo lobbyCreationInfo;
//			csm.packet >> lobbyCreationInfo;
//			std::cout << "Request from client: " << csm.header.clientId << " to create a lobby" << std::endl;
//			int lobbyId = createLobby(lobbyCreationInfo);
//			if (lobbyId != -1) {
//				if (autoJoin && client != nullptr) {
//					handleJoinRequest(client, lobbyId);
//				}
//			}
//		}
//		else if (type == ClientToServer::packageType::CreateGroup) {
//			std::cout << "Request from client: " << csm.header.clientId << " to create a group" << std::endl;
//			createGroup(client);
//		}
//		else if (type == ClientToServer::packageType::JoinGroup) {
//			GroupId gid;
//			csm.packet >> gid;
//
//			std::cout << "Request from client: " << csm.header.clientId << " to join group " << gid << std::endl;
//			std::shared_ptr<ClientGroup> groupToJoin = getGroup(gid);
//			if (groupToJoin != nullptr)
//				groupToJoin->connect(client);
//		}
//		else if (type == ClientToServer::packageType::LeaveGroup) {
//			GroupId gid = client->getConnectedGroupId();
//			std::cout << "Request from client: " << csm.header.clientId << " to leave group " << gid << std::endl;
//			group->disconnect(client, NetShared::LeaveGroupCause::Voluntary);
//		}
//		else if (type == ClientToServer::packageType::FollowGroup) {
//			std::cout << "Request from client: " << csm.header.clientId << " to follow group " << client->getConnectedGroupId() << std::endl;
//			if (isInGroup) {
//				// check status
//				NetShared::GroupStatus status = group->getInfo().status;
//				if (status == NetShared::GroupStatus::InLobby || status == NetShared::GroupStatus::InGame) {
//					// find lobby with group
//					std::shared_ptr<Lobby> lobby = getLobby(group->getConnectedLobbyId());
//					if (lobby != nullptr) {
//						// join lobby
//						lobby->connect(client);
//					}
//				}
//			}
//			else {
//				std::cout << "Warning: Client " << csm.header.clientId << " is not in a group!" << std::endl;
//			}
//		}
//		else if (type == ClientToServer::packageType::JoinMatchmaking) {
//			MatchmakingSearchInfo info;
//			csm.packet >> info;
//			handleJoinMatchmakingRequest(client, info);
//		}
//		else if (type == ClientToServer::packageType::LeaveMatchmaking) {
//			handleLeaveMatchmakingRequest(client);
//		}
//		else if (type == ClientToServer::packageType::SetName)
//		{
//			std::string name;
//			csm.packet >> name;
//			std::cout << "Request to change name from client: " << csm.header.clientId << ". New name: " << name << std::endl;
//			client->setName(name);
//		}
//		else if (type == ClientToServer::packageType::GetLobbyList)
//		{
//			sf::Packet packet;
//			packet << ServerToClient::packageType::LobbyList;
//
//			std::vector<NetShared::LobbyInfo> vec;
//
//			for (int i = 0; i < m_lobbys.size(); i++)
//			{
//				std::shared_ptr<Lobby> lobby = m_lobbys.at(i);
//				NetShared::LobbyInfo temp;
//				temp.id = lobby->getID();
//				temp.name = lobby->getName();
//				temp.nrOfPlayers = (int)lobby->getNrOfPlayers();
//				temp.nrOfMaxPlayers = lobby->getSettings().playerCapacity;
//				temp.nrOfSpectators = (int)lobby->getNrOfSpectators();
//				temp.inLobby = lobby->inLobby();
//				temp.lockedSettings = lobby->getSettings().lockedSettings;
//				temp.gamemode = (lobby->getSettings().teams ? GameModeType::Teams : GameModeType::FreeForAll);
//
//				vec.push_back(temp);
//			}
//
//			packet << vec;
//
//			if (client != nullptr)
//			{
//				client->sendPacket(packet);
//			}
//		}
//		else
//		{
//			std::cout << "Unhandled package!\n";
//		}
//	}
//}

int Server::createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo)
{
	int id = -1;
	//Find the lowest lobbyID we can use
	for (int iterId = 0; iterId < 128; iterId++)
	{
		bool exists = false;
		for (int iterLobby = 0; iterLobby < m_lobbys.size(); iterLobby++)
		{
			if (m_lobbys.at(iterLobby)->getID() == iterId)
			{
				exists = true;
			}
		}
		if (!exists)
		{
			id = iterId;
			break;
		}
	}

	if (id != -1)
	{
		lobbyCreationInfo.name;
		bool teams = (lobbyCreationInfo.gamemode == GameModeType::Teams);
		std::shared_ptr<Lobby> lobby(new Lobby(
			lobbyCreationInfo.name,
			(int)lobbyCreationInfo.playerCapacity,
			!lobbyCreationInfo.isCustom,
			teams,
			lobbyCreationInfo.isPrivate,
			id)
		);
		m_lobbys.push_back(lobby);
	}
	return id;
}

bool Server::removeLobby(int id)
{
	bool result = false;
	size_t nrOfLobbies = m_lobbys.size();

	for (int i = 0; i < nrOfLobbies; i++)
	{
		if (m_lobbys.at(i)->getID() == id)
		{
			m_lobbys[i]->disconnectAll();
			m_lobbys.erase(m_lobbys.begin() + i);
			result = true;
			break;
		}
	}
	if (result)
		std::cout << "Removed lobby " << id << std::endl;
	return result;
}

std::shared_ptr<Lobby> Server::getLobby(int lobbyId)
{
	if (lobbyId != -1) {
		for (size_t i = 0; i < m_lobbys.size(); i++)
		{
			if (m_lobbys.at(i)->getID() == lobbyId)
				return m_lobbys.at(i);
		}
	}
	return std::shared_ptr<Lobby>();
}

void Server::handleJoinRequest(const std::shared_ptr<GameClientConnection>& client, int lobbyId)
{
	if (client == nullptr)
		return;

	std::shared_ptr<ClientGroup> group = getGroup(client->getConnectedGroupId());
	bool isInGroup = (group != nullptr);
	bool hasGroupAuthority = (isInGroup && group->getHost() == client);

	std::shared_ptr<Lobby> lobby = getLobby(lobbyId);
	if (isInGroup) {
		if (hasGroupAuthority) {
			// group request
			std::cout << "Request from group " << group->getId() << " to join lobby " << lobbyId << std::endl;
			lobby->connect(group);
		}
		else {
			// player request in group
			std::cout << "Request from client " << client->getConnection()->getId() << " in group " << group->getId() << " to join lobby " << lobbyId << std::endl;
			// disconnect from group
			group->disconnect(client, NetShared::LeaveGroupCause::Voluntary);
			// join lobby
			lobby->connect(client);
		}
	}
	else {
		// Player request
		std::cout << "Request from client: " << client->getConnection()->getId() << " to join lobby " << lobbyId << std::endl;
		lobby->connect(client);
	}
}

std::shared_ptr<ClientGroup> Server::getGroup(GroupId gid) const
{
	if (gid != -1) {
		for (size_t i = 0; i < m_clientGroups.size(); i++)
		{
			if (m_clientGroups[i]->getId() == gid) {
				return m_clientGroups[i];
			}
		}
	}
	return std::shared_ptr<ClientGroup>();
}

GroupId Server::newGroupId() const
{
	int range = 10000;
	if ((int)m_clientGroups.size() >= range)
		return -1; // max groups reached, return invalid groupId

	int id = rand() % range; // generate random number
	// increment id until not found
	bool safeId = false;
	while (!safeId)
	{
		std::shared_ptr<ClientGroup> group = getGroup(id);
		if (group.get() == nullptr)
			safeId = true; // didnt find id in existing groups. Considered safe group id.
	}
	return id;
}

std::shared_ptr<ClientGroup> Server::createGroup(std::shared_ptr<GameClientConnection> client)
{
	if (client == nullptr) {
		std::cout << "Client is nullptr!" << std::endl;
		return std::shared_ptr<ClientGroup>();
	}
	if (client->getConnectedGroupId() != -1) {
		std::cout << "Warning: Client " << client->getConnection()->getId() << " is already in group " << client->getConnectedGroupId() << std::endl;
		return std::shared_ptr<ClientGroup>();
	}

	GroupId gid = newGroupId();
	if (gid != -1) {
		// create group with host
		// host gets connected to group in construction
		m_clientGroups.push_back(std::make_shared<ClientGroup>(gid));
		std::cout << "Created group " << gid << std::endl;
		m_clientGroups.back()->connect(client); // will become host of group
		return m_clientGroups.back();
	}
	else {
		std::cout << "Warning: Failed creating group!" << std::endl;
		return std::shared_ptr<ClientGroup>(); // failed creating group
	}
}

bool Server::removeGroup(GroupId gid)
{
	// remove from group list
	for (size_t i = 0; i < m_clientGroups.size(); i++)
	{
		if (m_clientGroups[i]->getId() == gid) {
			std::shared_ptr<ClientGroup> group = m_clientGroups[i];
			// disconnect from lobby
			if (group->getConnectedLobbyId() != -1) {
				std::shared_ptr<Lobby> lobby = getLobby(group->getConnectedLobbyId());
				if (lobby != nullptr) {
					lobby->disconnect(group);
				}
			}
			// disconnect from matchmaking
			disconnectFromMatchmaking(group);
			// force members to leave
			group->disconnectAllMembers(NetShared::LeaveGroupCause::ServerKicked);
			// erase group
			m_clientGroups.erase(m_clientGroups.begin() + i);
			std::cout << "Removed group " << gid << std::endl;
			return true;
		}
	}
	return false;
}

//bool Server::removeClient(ClientId idToRemove)
//{
//	std::shared_ptr<GameClientConnection> client = getClient(idToRemove);
//
//	// remove from lobbies
//	for (size_t j = 0; j < m_lobbys.size(); j++)
//	{
//		if (m_lobbys.at(j)->getClient(idToRemove) != nullptr)
//			m_lobbys.at(j)->disconnect(client);
//	}
//
//	// remove from group
//	if (client->getConnectedGroupId() != -1) {
//		std::shared_ptr<ClientGroup> group = getGroup(client->getConnectedGroupId());
//		if (group != nullptr) {
//			group->disconnect(client, NetShared::LeaveGroupCause::ServerKicked);
//		}
//	}
//
//	// remove for matchmaking
//	disconnectFromMatchmaking(client);
//
//	// remove from client list
//	bool removed = false;
//	for (size_t i = 0; i < m_clients.size(); i++)
//	{
//		if (m_clients.at(i).get() == client.get())
//		{
//			m_clients.at(i).reset();
//			m_clients.erase(m_clients.begin() + i);
//			removed = true;
//			std::cout << "Client " << idToRemove << " removed from server!" << std::endl;
//			break;
//		}
//	}
//
//	return removed;
//}

std::shared_ptr<GameClientConnection> Server::getClient(ClientId clientId)
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->getConnection()->getId() == clientId)
		{
			return m_clients.at(i);
		}
	}
	return nullptr;
}

//uint8_t Server::getClientVectorIndex(std::shared_ptr<GameClientConnection> client) const
//{
//	for (uint8_t i = 0; i < m_clients.size(); i++)
//	{
//		if (m_clients.at(i)->getId() == client->getId())
//		{
//			return i;
//		}
//	}
//	return NULL;
//}

void Server::run(double dt)
{
	Profiler::start("Update Network");
	Network::update(dt);
	Profiler::stop();

	////Accept an incoming client if any
	//Profiler::start("acceptClient");
	//acceptClient();
	//Profiler::stop();

	////Handle all packages received so far
	//Profiler::start("handlePackages");
	//handlePackageDeque();
	//Profiler::stop();

	//Run updates for the lobbies
	Profiler::start("lobby->run");
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		m_lobbys.at(i)->run();
	}
	Profiler::stop();

	// handle lobby cleaning
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		Lobby& lobby = *m_lobbys[i].get();
		if (lobby.getNrOfPlayers() == 0 && lobby.getTimeEmpty() > LOBBY_ERASE_DELAY) {
			removeLobby(lobby.getID());
		}
	}

	//// Handle disconnects
	//Profiler::start("clearing disconnected clients");
	//for (size_t i = 0; i < m_clients.size(); i++)
	//{
	//	if (!m_clients.at(i)->isConnected())
	//		removeClient(m_clients.at(i)->getId());
	//}
	//Profiler::stop();

	// Clean groups that are empty
	for (size_t i = 0; i < m_clientGroups.size(); i++)
	{
		if (m_clientGroups[i]->isEmpty())
			removeGroup(m_clientGroups[i]->getId());
	}

	// Handle Matchmaking
	Profiler::start("Matchmaking");
	updateMatchmaking(dt);
	Profiler::stop();

	Profiler::start("imguiProperties");
	imguiProperties();
	Profiler::stop();

	////Start UDP thread
	//if (!m_udpThreadStarted)
	//{
	//	m_udpThread = std::make_shared<std::thread>(&Server::receiveUdpMessage, this);
	//	m_udpThreadStarted = true;
	//}
}

void Server::imguiProperties()
{
	std::string lobbyName;
	std::string lobbyInfo;
	if (ImGui::Begin("Lobbies"/*, NULL, ImGuiWindowFlags_None*/))
	{
		for (size_t i = 0; i < m_lobbys.size(); i++)
		{
			lobbyName = "Lobby: " + std::to_string(m_lobbys.at(i)->getID());
			if (ImGui::Button("Kill"))
			{
				m_lobbys.at(i)->endGame();
			}
			ImGui::BulletText(lobbyName.c_str());
			lobbyInfo = "Players: " + std::to_string(m_lobbys.at(i)->getNrOfPlayers());
			if (!m_lobbys.at(i)->inLobby())
				lobbyInfo.append(" - In Game");
			else
				lobbyInfo.append(" - In Lobby");

			ImGui::Indent(15.0f);
			ImGui::BulletText(lobbyInfo.c_str());
			int nrShards = 0;
			for (int j = 0; j < m_lobbys.at(i)->getNrOfPlayers(); j++)
			{
				nrShards += (int)m_lobbys.at(i)->m_lobbyPlayers->at(j)->m_mineralShards.size();
			}
			std::string temp = "m_mineralShards: " + std::to_string(nrShards);
			ImGui::BulletText(temp.c_str());
			int nrBombs = 0;
			for (int j = 0; j < m_lobbys.at(i)->getNrOfPlayers(); j++)
			{
				nrBombs += (int)m_lobbys.at(i)->m_lobbyPlayers->at(j)->getBombs()->size();
			}
			temp = "m_bombs: " + std::to_string(nrBombs);
			ImGui::BulletText(temp.c_str());
			temp = "m_powerUpEventQueue: " + std::to_string(m_lobbys.at(i)->m_powerUpEventQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_powerUpBoxEventQueue: " + std::to_string(m_lobbys.at(i)->m_powerUpBoxEventQueue.size());
			ImGui::BulletText(temp.c_str());
			//temp = "m_animationQueue: " + std::to_string(m_lobbys.at(i)->m_animationQueue.size());
			//ImGui::BulletText(temp.c_str());
			temp = "m_dropQueue: " + std::to_string(m_lobbys.at(i)->m_dropQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_mineralDrops: " + std::to_string(m_lobbys.at(i)->m_mineralDrops.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_killfeedQueue: " + std::to_string(m_lobbys.at(i)->m_killfeedQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_explosionQueue: " + std::to_string(m_lobbys.at(i)->m_explosionQueue.size());
			ImGui::BulletText(temp.c_str());
			if (ImGui::Button("Kill"))
			{
				m_lobbys.at(i)->endGame();
			}
			ImGui::Unindent(15.0f);
		}
		if (ImGui::Button("Create new lobby"))
		{
			createLobby();
		}
	}
	ImGui::End();
}

//void Server::acceptClient()
//{
//	ThreadPool::getInstance()->queue([this]
//		{
//			if (m_newClientMutex.try_lock())//Only one thread should accept new clients at a time
//			{
//
//				std::shared_ptr<sf::TcpSocket> receiverSocket = std::make_shared<sf::TcpSocket>();
//				std::shared_ptr<sf::TcpSocket> senderSocket = std::make_shared<sf::TcpSocket>();
//				sf::Socket::Status acceptingStatus = m_receiverListenSocket.accept(*receiverSocket);
//				sf::Socket::Status acceptingSenderStatus = sf::Socket::Status::NotReady;
//				bool succeeded = false;
//				std::shared_ptr<GameClientConnection> client = std::make_shared<GameClientConnection>();
//
//				sf::Packet packet;
//				switch (acceptingStatus)
//				{
//				case sf::Socket::Done:
//					//Receiver connected
//					acceptingSenderStatus = m_senderListenSocket.accept(*senderSocket);
//
//					switch (acceptingSenderStatus)
//					{
//					case sf::Socket::Done:
//						//Both connected, connection approved
//						client->connect(createNewClientID(), senderSocket, receiverSocket);
//
//						//Add the client to our list of clients
//						m_clients.push_back(client);
//
//						//Send the new id to the client
//						packet << ServerToClient::packageType::ClientId;
//						packet << client->getId();
//						client->getSenderSocket()->send(packet); //New connection, doesnt need the multithreaded sending version
//
//						//Output
//						std::cout << client->getName() << "(" << client->getId() << ")" << " connected to server" << std::endl;
//
//						activateClientThread(client);
//						break;
//					default:
//#if DEV_MODE
//						std::cout << "Error connecting with client at second socket. Error code " << acceptingSenderStatus << std::endl;
//#endif
//						receiverSocket->disconnect();
//						senderSocket->disconnect();
//						break;
//					}
//
//					break;
//				case sf::Socket::NotReady:
//					//No connection, do nothing
//					break;
//				default:
//#if DEV_MODE
//					std::cout << "Error connecting with client at first socket. Error code " << acceptingStatus << std::endl;
//#endif
//					receiverSocket->disconnect();
//					break;
//				}
//				m_newClientMutex.unlock();
//			}
//		});
//}

//void Server::receiveMessage(std::shared_ptr<GameClientConnection> client)
//{
//#if DEV_MODE
//	std::cout << "Thread(" << std::hex << std::this_thread::get_id() << std::dec << ") receiving for clientId " << client->getId() << std::endl;
//#endif
//	while (client->isConnected())
//	{
//		//Receive the packet
//		sf::Packet incomingPacket;
//
//		//ClientToServerMessage csm;
//		ClientToServer::CSM csm;
//
//		sf::Socket::Status status = client->receivePacket(incomingPacket);
//
//		switch (status)
//		{
//		case sf::Socket::Done:
//			incomingPacket >> csm.header;
//			csm.packet = incomingPacket;
//
//			if (csm.header.lobbyId == UINT8_MAX)
//			{
//				m_receiveMutex.lock();
//				m_receivedMessages.push_back(csm); //Should be atomic and be support during MT
//				m_receiveMutex.unlock();
//			}
//			else
//			{
//				for (size_t i = 0; i < m_lobbys.size(); i++)
//				{
//					if (m_lobbys.at(i)->getID() == csm.header.lobbyId)
//					{
//						m_lobbys.at(i)->pushBackPacket(csm);
//						break;
//					}
//				}
//			}
//			break;
//		case sf::Socket::NotReady:
//			//std::cout << "Error receiving packet from " << client->clientId << "not ready" << std::endl;
//			break;
//		case sf::Socket::Partial:
//			std::cout << "Error receiving packet from " << client->getId() << "Partial" << std::endl;
//			break;
//		case sf::Socket::Disconnected:
//			std::cout << "Client " << client->getId() << " disconnected while receiving messages" << std::endl;
//			client->disableConnection();
//			break;
//		case sf::Socket::Error:
//			std::cout << "Error receiving packet from " << client->getId() << "Error" << std::endl;
//			break;
//		default:
//			std::cout << "Error receiving packet from " << client->getId() << "Unhandled" << std::endl;
//			break;
//		}
//	}
//}

//int Server::createNewClientID()
//{
//	int clientID = 0;
//	bool found = true;
//	while (found)
//	{
//		found = false;
//		clientID++;
//		for (size_t i = 0; i < m_clients.size(); i++)
//		{
//			if (m_clients.at(i)->getId() == clientID)
//			{
//				found = true;
//				break;
//			}
//
//		}
//	}
//	return clientID;
//}
//
//void Server::receiveUdpMessage()
//{
//	while (m_alive)
//	{
//		if (m_udpSelector.wait(sf::seconds(0.1f)))
//		{
//			//Varibles used for receiving packet
//			sf::Packet incomingPacket;
//			ClientInformation clientInfo;
//			sf::IpAddress sender;
//			unsigned short port;
//
//			//Receive packet. Sender and port are IP and port from packet source
//			sf::Socket::Status status = m_udpSocket->receive(incomingPacket, sender, port);
//
//			switch (status)
//			{
//			case sf::Socket::Done:
//				incomingPacket >> clientInfo;
//
//				if (clientInfo.lobbyIndex != UINT8_MAX)
//				{
//					for (size_t i = 0; i < m_lobbys.size(); i++)
//					{
//						if (m_lobbys.at(i)->getID() == clientInfo.lobbyIndex)
//						{
//							std::shared_ptr<Player> player = m_lobbys.at(i)->getPlayer(clientInfo.clientId);
//							if (player.get()) {
//								player->setPos(clientInfo.position);
//								player->setRot(clientInfo.rotation);
//								player->getClient()->setIpAndPort(sender, port);
//								player->startGrapple(clientInfo.gd.startGrapple, clientInfo.gd.grapplePos, clientInfo.gd.grappleDir);
//								player->stopGrapple(clientInfo.gd.stopGrapple);
//							}
//
//							std::shared_ptr<Spectator> spectator = m_lobbys.at(i)->getSpectator(clientInfo.clientId);
//							if (spectator.get()) {
//								spectator->getClient()->setIpAndPort(sender, port);
//							}
//							break;
//						}
//					}
//				}
//
//				break;
//			case sf::Socket::NotReady:
//				std::cout << "Error receiving UDP packet : Not ready" << std::endl;
//				break;
//			case sf::Socket::Partial:
//				std::cout << "Error receiving UDP packet : Partial" << std::endl;
//				break;
//			case sf::Socket::Disconnected:
//				std::cout << "Error receiving UDP packet : Disconnected" << std::endl;
//				break;
//			case sf::Socket::Error:
//				std::cout << "Error receiving UDP packet : Error" << std::endl;
//				break;
//			default:
//				std::cout << "Error receiving UDP packet : Unhandled" << std::endl;
//				break;
//			}
//		}
//
//
//	}
//}

bool Server::findMatchmakingClient(int& index, const std::shared_ptr<GameClientConnection>& client)
{
	for (size_t i = 0; i < m_matchmaking_clients.size(); i++)
	{
		if (m_matchmaking_clients[i].client == client) {
			index = (int)i;
			return true;
		}
	}
	return false;
}

bool Server::findMatchmakingGroup(int& index, const std::shared_ptr<ClientGroup>& group)
{
	for (size_t i = 0; i < m_matchmaking_groups.size(); i++)
	{
		if (m_matchmaking_groups[i].group == group) {
			index = (int)i;
			return true;
		}
	}
	return false;
}

void Server::connectToMatchmaking(const std::shared_ptr<GameClientConnection>& client, const MatchmakingSearchInfo& info)
{
	int idx = -1;
	if (findMatchmakingClient(idx, client))
		return; // already in matchmaking

	Matchmaking::ClientItem mmClient;
	mmClient.client = client;
	mmClient.id = client->getConnection()->getId();
	mmClient.info = info;
	mmClient.timeInQueue = 0.f;
	m_matchmaking_clients.push_back(mmClient);

	std::cout << "Connecing client " << client->getConnection()->getId() << " to matchmaking." << std::endl;

	client->getConnection()->send(ServerToClient::packageType::JoinedMatchmaking);
}

void Server::connectToMatchmaking(const std::shared_ptr<ClientGroup>& group, const MatchmakingSearchInfo& info)
{
	int idx = -1;
	if (findMatchmakingGroup(idx, group))
		return; // already in matchmaking

	Matchmaking::GroupItem mmGroup;
	mmGroup.group = group;
	mmGroup.id = group->getId();
	mmGroup.groupSize = (int)group->getClients().size();
	mmGroup.info = info;
	mmGroup.timeInQueue = 0.f;
	m_matchmaking_groups.push_back(mmGroup);

	group->setStatus(NetShared::GroupStatus::Searching);

	std::cout << "Connecing group " << group->getId() << " to matchmaking." << std::endl;

	sf::Packet packet = ClientConnection::createMessage(ServerToClient::packageType::JoinedMatchmaking);
	group->sendPacket(packet);
}

void Server::disconnectFromMatchmaking(const std::shared_ptr<GameClientConnection>& client)
{
	int idx = -1;
	if (findMatchmakingClient(idx, client)) {
		client->getConnection()->send(ServerToClient::packageType::LeftMatchmaking);
		m_matchmaking_clients.erase(m_matchmaking_clients.begin() + idx);
		std::cout << "Disconnected client " << client->getConnection()->getId() << " from matchmaking." << std::endl;
	}
}

void Server::disconnectFromMatchmaking(const std::shared_ptr<ClientGroup>& group)
{
	int idx = -1;
	if (findMatchmakingGroup(idx, group)) {
		sf::Packet packet;
		packet << ServerToClient::packageType::LeftMatchmaking;
		group->sendPacket(packet);
		m_matchmaking_groups.erase(m_matchmaking_groups.begin() + idx);
		group->setStatus(NetShared::GroupStatus::Idling);
		std::cout << "Disconnected group " << group->getId() << " from matchmaking." << std::endl;
	}
}

void Server::handleJoinMatchmakingRequest(const std::shared_ptr<GameClientConnection>& client, const MatchmakingSearchInfo& info)
{
	if (client == nullptr)
		return;

	std::shared_ptr<ClientGroup> group = getGroup(client->getConnectedGroupId());
	bool isInGroup = (group != nullptr);
	bool hasGroupAuthority = (isInGroup && group->getHost() == client);

	if (isInGroup) {
		// Player in group request
		if (hasGroupAuthority) {
			// group request
			std::cout << "Request from group " << group->getId() << " to join matchmaking." << std::endl;
			connectToMatchmaking(group, info);
		}
		else {
			// player request in group
			std::cout << "Request from client " << client->getId() << " in group " << group->getId() << " to join matchmaking." << std::endl;
			// disconnect from group
			group->disconnect(client, NetShared::LeaveGroupCause::Voluntary);
			// join lobby
			connectToMatchmaking(client, info);
		}
	}
	else {
		// Player request
		std::cout << "Request from client: " << client->getId() << " to join matchmaking." << std::endl;
		connectToMatchmaking(client, info);
	}
}

void Server::handleLeaveMatchmakingRequest(const std::shared_ptr<GameClientConnection>& client)
{
	if (client == nullptr)
		return;

	std::shared_ptr<ClientGroup> group = getGroup(client->getConnectedGroupId());
	bool isInGroup = (group != nullptr);
	bool hasGroupAuthority = (isInGroup && group->getHost() == client);

	if (isInGroup) {
		// Player in group request
		if (hasGroupAuthority) {
			// group request
			std::cout << "Request from group " << group->getId() << " to leave matchmaking." << std::endl;
			disconnectFromMatchmaking(group);
		}
		else {
			// player request in group
			std::cout << "Request from client " << client->getId() << " in group " << group->getId() << " to leave matchmaking." << std::endl;
			// disconnect from group
			group->disconnect(client, NetShared::LeaveGroupCause::Voluntary);
			// join lobby
			disconnectFromMatchmaking(client);
		}
	}
	else {
		// Player request
		std::cout << "Request from client: " << client->getId() << " to leave matchmaking." << std::endl;
		disconnectFromMatchmaking(client);
	}
}

void Server::updateMatchmaking(double dt)
{
	//simulateMatchmaking();

	const uint8_t typeCount = static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH);
	std::array<Matchmaking::Bucket, typeCount> buckets = {
		Matchmaking::Bucket(MatchmakeGamemodeType::FFA4P),
		Matchmaking::Bucket(MatchmakeGamemodeType::FFA8P),
		Matchmaking::Bucket(MatchmakeGamemodeType::Teams2),
		Matchmaking::Bucket(MatchmakeGamemodeType::Teams4),
	};

	// init buckets
	std::array<Matchmaking::BucketMatchmakeState, static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH)> bucketStates;
	for (uint8_t iBucket = 0; iBucket < typeCount; iBucket++)
	{
		Matchmaking::Bucket& bucket = buckets[iBucket];
		uint8_t gamemodeTypeAsIdx = static_cast<uint8_t>(bucket.type);
		int bucketTotalClientCount = 0;
		// add clients to bucket if seaching for bucket's gamemode
		for (size_t iClient = 0; iClient < m_matchmaking_clients.size(); iClient++)
		{
			bool searchingForGameMode = m_matchmaking_clients[iClient].info.searchFlags[gamemodeTypeAsIdx];
			if (searchingForGameMode) {
				bucket.items.push_back(Matchmaking::BucketItem(m_matchmaking_clients[iClient]));
				bucketTotalClientCount += bucket.items.back().count;
			}
		}
		// add group to bucket if seaching for bucket's gamemode
		for (size_t iGroup = 0; iGroup < m_matchmaking_groups.size(); iGroup++)
		{
			bool searchingForGameMode = m_matchmaking_groups[iGroup].info.searchFlags[gamemodeTypeAsIdx];
			if (searchingForGameMode) {
				bucket.items.push_back(Matchmaking::BucketItem(m_matchmaking_groups[iGroup]));
				bucketTotalClientCount += bucket.items.back().count;
			}
		}
		// Sort items
		qsort(bucket.items.data(), bucket.items.size(), sizeof(Matchmaking::BucketItem), Matchmaking::bucketItemSortFunc_descending);
		// matchmake bucket
		if (bucketTotalClientCount >= MAX_PLAYERS_LOBBY) { // ignore low client count (only affects ffa4p)
			bucketStates[iBucket].hasMatch = bucket.findItemMatch(bucketStates[iBucket].indexList);
		}
	}

	static int avgWaitCount_clients = 0;
	static float avgWait_clients = 0;
	static int avgWaitCount_groups = 0;
	static float avgWait_groups = 0;
	static int avgWaitCount_all = 0;
	static float avgWait_all = 0;

	// Evaluate buckets
	static std::array<int, static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH)> bucketMatchesStarted;
	std::vector<int> bucketOptions;
	for (size_t i = 0; i < bucketStates.size(); i++)
	{
		if (bucketStates[i].hasMatch)
			bucketOptions.push_back((int)i);
	}
	if (bucketOptions.size() > 0) {
		// Select bucket
		int pickedBucketIdx = bucketOptions[rand() % bucketOptions.size()];
		Matchmaking::BucketMatchmakeState& pickedState = bucketStates[pickedBucketIdx];
		Matchmaking::Bucket& pickedBucket = buckets[pickedBucketIdx];

		// create lobby
		NetShared::LobbyCreationInfo lobbyInfo = createLobbyInfo(pickedBucket.type);
		int lobbyId = createLobby(lobbyInfo);
		if (lobbyId != -1) {
			// handled matched clients/groups
			bucketMatchesStarted[pickedBucketIdx]++;
			for (size_t iItem = 0; iItem < pickedState.indexList.size(); iItem++)
			{
				Matchmaking::BucketItem& item = pickedBucket.items[pickedState.indexList[iItem]];
				switch (item.type)
				{
				case Matchmaking::BucketItemType::Client: {
					// find client
					int idx = -1;
					for (size_t i = 0; i < m_matchmaking_clients.size(); i++)
					{
						if (m_matchmaking_clients[i].id == item.id) {
							idx = (int)i;
							break;
						}
					}
					if (idx != -1) {
						Matchmaking::ClientItem& mmClient = m_matchmaking_clients[idx];
						std::shared_ptr<GameClientConnection> client = mmClient.client;
						// collect info
						avgWaitCount_clients++;
						avgWait_clients = (avgWait_clients * (avgWaitCount_clients - 1) + mmClient.timeInQueue) / avgWaitCount_clients;
						avgWaitCount_all++;
						avgWait_all = (avgWait_all * (avgWaitCount_all - 1) + mmClient.timeInQueue) / avgWaitCount_all;
						// remove client
						disconnectFromMatchmaking(client);
						// client joins lobby
						if (mmClient.client.get())
							handleJoinRequest(client, lobbyId);
					}
					break;
				}
				case Matchmaking::BucketItemType::Group: {
					// remove groups
					int idx = -1;
					for (size_t i = 0; i < m_matchmaking_groups.size(); i++)
					{
						if (m_matchmaking_groups[i].id == item.id) {
							idx = (int)i;
							break;
						}
					}
					if (idx != -1) {
						Matchmaking::GroupItem& mmGroup = m_matchmaking_groups[idx];
						std::shared_ptr<ClientGroup> group = mmGroup.group;
						// collect info
						avgWaitCount_groups++;
						avgWait_groups = (avgWait_groups * (avgWaitCount_groups - 1) + mmGroup.timeInQueue) / avgWaitCount_groups;
						int gc = mmGroup.groupSize;
						avgWait_all = (avgWait_all * avgWaitCount_all + mmGroup.timeInQueue * gc) / (avgWaitCount_all + gc);
						avgWaitCount_all += gc;
						// remove group
						disconnectFromMatchmaking(group);
						// client joins lobby
						if (mmGroup.group.get())
							handleJoinRequest(group->getHost(), lobbyId);
					}
					break;
				}
				}
			}
		}
	}

	// update queued players/groups
	for (size_t i = 0; i < m_matchmaking_clients.size(); i++)
	{
		m_matchmaking_clients[i].timeInQueue += (float)dt;
		// send matchmkaing info
		ServerToClient::MatchmakingClientInfo info;
		info.timeInQueue = m_matchmaking_clients[i].timeInQueue;
		info.queuedPlayers = 0;
		info.expectedQueueTime = 0;

		sf::Packet packet = m_matchmaking_clients[i].client->getConnection()->createMessage(ServerToClient::packageType::MatchmakingInfo);
		packet << info;
		m_matchmaking_clients[i].client->getConnection()->send(packet);
	}
	for (size_t i = 0; i < m_matchmaking_groups.size(); i++)
	{
		m_matchmaking_groups[i].timeInQueue += (float)dt;
		// send matchmkaing info
		for (size_t i = 0; i < m_matchmaking_groups[i].group->getClients().size(); i++)
		{
			std::shared_ptr<GameClientConnection> client = m_matchmaking_groups[i].group->getClients()[i];
			ServerToClient::MatchmakingClientInfo info;
			info.timeInQueue = m_matchmaking_groups[i].timeInQueue;
			info.queuedPlayers = 0;
			info.expectedQueueTime = 0;

			sf::Packet packet = client->getConnection()->createMessage(ServerToClient::packageType::MatchmakingInfo);
			packet << info;
			client->getConnection()->send(packet);
		}
	}

	// display matchmaking info in imgui 
	if (ImGui::Begin("Matchmaking")) {
		ImGui::Text("Bucket Info");
		for (size_t i = 0; i < buckets.size(); i++)
			ImGui::Text("(%i): %i", i, buckets[i].items.size());
		ImGui::Text("Matches Started");
		for (size_t i = 0; i < bucketMatchesStarted.size(); i++)
			ImGui::Text("(%i): %i", i, bucketMatchesStarted[i]);
		ImGui::Text("Avg Wait Clients: %.2f", avgWait_clients);
		ImGui::Text("Avg Wait Groups : %.2f", avgWait_groups);
		ImGui::Text("Avg Wait All    : %.2f", avgWait_all);
	}
	ImGui::End();
}

void Server::simulateMatchmaking()
{
	static int clientIdCounter = 1;
	static int groupIdCounter = 1;

	if (rand() % 5 == 0) {
		// player or group joins
		if (rand() % 15 != 0) {
			// player
			Matchmaking::ClientItem c;
			int flags = 1 + (rand() % ((int)pow(2, static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH)) - 1));
			c.info.searchFlags = flags;
			c.id = clientIdCounter++;
			m_matchmaking_clients.push_back(c);
		}
		else {
			// group
			Matchmaking::GroupItem g;
			g.groupSize = 2 + rand() % (MAX_PLAYERS_LOBBY - 1);
			int flags;
			if (g.groupSize > 4)
				flags = 2 + (rand() % ((int)pow(2, static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH)) - 2));
			else
				flags = 1 + (rand() % ((int)pow(2, static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH)) - 1));
			g.info.searchFlags = flags;
			g.id = groupIdCounter++;
			m_matchmaking_groups.push_back(g);
		}
	}
	for (size_t i = 0; i < m_matchmaking_clients.size(); i++)
		m_matchmaking_clients[i].timeInQueue += 1.f;
	for (size_t i = 0; i < m_matchmaking_groups.size(); i++)
		m_matchmaking_groups[i].timeInQueue += 1.f;
}

NetShared::LobbyCreationInfo Server::createLobbyInfo(MatchmakeGamemodeType type) const
{
	NetShared::LobbyCreationInfo lobbyInfo;
	switch (type)
	{
	case MatchmakeGamemodeType::FFA4P:
		lobbyInfo.name = L"Quickplay";
		lobbyInfo.gamemode = GameModeType::FreeForAll;
		lobbyInfo.playerCapacity = 4;
		lobbyInfo.isCustom = false;
		lobbyInfo.isPrivate = false;
		break;
	case MatchmakeGamemodeType::FFA8P:
		lobbyInfo.name = L"Quickplay";
		lobbyInfo.gamemode = GameModeType::FreeForAll;
		lobbyInfo.playerCapacity = 8;
		lobbyInfo.isCustom = false;
		lobbyInfo.isPrivate = false;
		break;
	case MatchmakeGamemodeType::Teams2:
		lobbyInfo.name = L"Quickplay";
		lobbyInfo.gamemode = GameModeType::Teams;
		lobbyInfo.playerCapacity = 8;
		lobbyInfo.isCustom = false;
		lobbyInfo.isPrivate = false;
		break;
	case MatchmakeGamemodeType::Teams4:
		lobbyInfo.name = L"Quickplay";
		lobbyInfo.gamemode = GameModeType::Teams;
		lobbyInfo.playerCapacity = 8;
		lobbyInfo.isCustom = false;
		lobbyInfo.isPrivate = false;
		break;
	default:
		lobbyInfo.name = L"Quickplay";
		lobbyInfo.gamemode = GameModeType::FreeForAll;
		lobbyInfo.playerCapacity = 8;
		lobbyInfo.isCustom = false;
		lobbyInfo.isPrivate = false;
		break;
	}
	return lobbyInfo;
}

void Server::onConnect(std::shared_ptr<ClientConnection> client)
{
	std::shared_ptr<GameClientConnection> gameClient = std::make_shared<GameClientConnection>(client);
	m_clients.push_back(gameClient);

	{ // send id to connected player
		int predefinedId_setClientId = -1; // -1 is reserved for client id
		client->send(predefinedId_setClientId, client->getId());
	}
}

void Server::onDisconnect(std::shared_ptr<ClientConnection> client)
{
	ClientId idToRemove = client->getId();
	std::shared_ptr<GameClientConnection> gameClient = getClient(idToRemove);

	// remove from lobbies
	for (size_t j = 0; j < m_lobbys.size(); j++)
	{
		if (m_lobbys.at(j)->getClient(idToRemove) != nullptr)
			m_lobbys.at(j)->disconnect(gameClient);
	}

	// remove from group
	if (gameClient->getConnectedGroupId() != -1) {
		std::shared_ptr<ClientGroup> group = getGroup(gameClient->getConnectedGroupId());
		if (group != nullptr) {
			group->disconnect(gameClient, NetShared::LeaveGroupCause::ServerKicked);
		}
	}

	// remove for matchmaking
	disconnectFromMatchmaking(gameClient);

	// remove from client list
	bool removed = false;
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i).get() == gameClient.get())
		{
			m_clients.at(i).reset();
			m_clients.erase(m_clients.begin() + i);
			removed = true;
			std::cout << "Client " << idToRemove << " removed from server!" << std::endl;
			break;
		}
	}
}

void Server::onMessage(const std::shared_ptr<ClientConnection>& clientConnection, int id, sf::Packet receivedPacket)
{
	ClientToServer::ServerMessage type = (ClientToServer::ServerMessage)id;

	std::shared_ptr<GameClientConnection> client = getClient(clientConnection->getId());
	if (client.get() == nullptr) {
		return; // game client doesnt exist, ignore message
	}
	std::shared_ptr<ClientGroup> group = getGroup(client->getConnectedGroupId());
	bool isInGroup = (group != nullptr);
	bool hasGroupAuthority = (isInGroup && group->getHost() == client);

	if (type == ClientToServer::ServerMessage::JoinLobby)
	{
		int lobbyId;
		receivedPacket >> lobbyId;

		handleJoinRequest(client, lobbyId);
	}
	else if (type == ClientToServer::ServerMessage::JoinAsSpectator)
	{
		int lobbyId;
		receivedPacket >> lobbyId;

		std::cout << "Request from client: " << clientConnection->getId() << " to spectate lobby " << lobbyId << std::endl;

		std::shared_ptr<Lobby> lobby = getLobby(lobbyId);
		if (lobby != nullptr) {
			if (hasGroupAuthority) {
				// group request
				lobby->connect(group);
			}
			else {
				// player request
				lobby->connect(client);
			}
		}
	}
	else if (type == ClientToServer::ServerMessage::CreateLobby) {
		bool autoJoin;
		receivedPacket >> autoJoin;
		NetShared::LobbyCreationInfo lobbyCreationInfo;
		receivedPacket >> lobbyCreationInfo;
		std::cout << "Request from client: " << clientConnection->getId() << " to create a lobby" << std::endl;
		int lobbyId = createLobby(lobbyCreationInfo);
		if (lobbyId != -1) {
			if (autoJoin && client != nullptr) {
				handleJoinRequest(client, lobbyId);
			}
		}
	}
	else if (type == ClientToServer::ServerMessage::CreateGroup) {
		std::cout << "Request from client: " << clientConnection->getId() << " to create a group" << std::endl;
		createGroup(client);
	}
	else if (type == ClientToServer::ServerMessage::JoinGroup) {
		GroupId gid;
		receivedPacket >> gid;

		std::cout << "Request from client: " << clientConnection->getId() << " to join group " << gid << std::endl;
		std::shared_ptr<ClientGroup> groupToJoin = getGroup(gid);
		if (groupToJoin != nullptr)
			groupToJoin->connect(client);
	}
	else if (type == ClientToServer::ServerMessage::LeaveGroup) {
		GroupId gid = client->getConnectedGroupId();
		std::cout << "Request from client: " << clientConnection->getId() << " to leave group " << gid << std::endl;
		group->disconnect(client, NetShared::LeaveGroupCause::Voluntary);
	}
	else if (type == ClientToServer::ServerMessage::FollowGroup) {
		std::cout << "Request from client: " << clientConnection->getId() << " to follow group " << client->getConnectedGroupId() << std::endl;
		if (isInGroup) {
			// check status
			NetShared::GroupStatus status = group->getInfo().status;
			if (status == NetShared::GroupStatus::InLobby || status == NetShared::GroupStatus::InGame) {
				// find lobby with group
				std::shared_ptr<Lobby> lobby = getLobby(group->getConnectedLobbyId());
				if (lobby != nullptr) {
					// join lobby
					lobby->connect(client);
				}
			}
		}
		else {
			std::cout << "Warning: Client " << clientConnection->getId() << " is not in a group!" << std::endl;
		}
	}
	else if (type == ClientToServer::ServerMessage::JoinMatchmaking) {
		MatchmakingSearchInfo info;
		receivedPacket >> info;
		handleJoinMatchmakingRequest(client, info);
	}
	else if (type == ClientToServer::ServerMessage::LeaveMatchmaking) {
		handleLeaveMatchmakingRequest(client);
	}
	else if (type == ClientToServer::ServerMessage::SetName)
	{
		std::string name;
		receivedPacket >> name;
		std::cout << "Request to change name from client: " << clientConnection->getId() << ". New name: " << name << std::endl;
		client->setName(name);
	}
	else if (type == ClientToServer::ServerMessage::GetLobbyList)
	{
		std::vector<NetShared::LobbyInfo> vec;
		vec.reserve(m_lobbys.size());
		for (int i = 0; i < m_lobbys.size(); i++)
		{
			std::shared_ptr<Lobby> lobby = m_lobbys.at(i);
			NetShared::LobbyInfo temp;
			temp.id = lobby->getID();
			temp.name = lobby->getName();
			temp.nrOfPlayers = (int)lobby->getNrOfPlayers();
			temp.nrOfMaxPlayers = lobby->getSettings().playerCapacity;
			temp.nrOfSpectators = (int)lobby->getNrOfSpectators();
			temp.inLobby = lobby->inLobby();
			temp.lockedSettings = lobby->getSettings().lockedSettings;
			temp.gamemode = (lobby->getSettings().teams ? GameModeType::Teams : GameModeType::FreeForAll);

			vec.push_back(temp);
		}

		sf::Packet packet = clientConnection->createMessage(ServerToClient::packageType::LobbyList);
		packet << vec;
		clientConnection->send(packet);
	}
	else if (type == ClientToServer::ServerMessage::MessageToLobby) {
		int lobbyId;
		receivedPacket >> lobbyId;
		for (size_t i = 0; i < m_lobbys.size(); i++)
		{
			if (m_lobbys[i]->getID() == lobbyId) {
				m_lobbys[i]->onMessage(clientConnection, std::move(receivedPacket));
				// TODO give message to lobby
				break;
			}
		}
	}
	else
	{
		std::cout << "(Server) Unhandled package! Message Type: " << (int)type << std::endl;
	}
}

//void Server::sendMessageForThread(std::shared_ptr<ServerClient> client)
//{
//#if DEV_MODE
//	std::cout << "Thread(" << std::hex << std::this_thread::get_id() << std::dec << ") sending clientId " << client->clientId << std::endl;
//#endif
//	Timer loopTimer;
//	while (*client->cThreadAlive)
//	{
//
//		while (client->cConnected && client->cOutGoingQueue->size() > 0)
//		{
//
//			sf::Socket::Status status = client->cSenderSocket->send(client->cOutGoingQueue->front());
//
//			switch (status)
//			{
//			case sf::Socket::Done:
//				client->cOutGoingMutex->lock();
//				client->cOutGoingQueue->pop();
//				client->cOutGoingMutex->unlock();
//				break;
//			case sf::Socket::NotReady:
//				break;
//			case sf::Socket::Partial:
//				while (status == sf::Socket::Partial)
//				{
//					status = client->cSenderSocket->send(client->cOutGoingQueue->front());
//				}
//				switch (status)
//				{
//				case sf::Socket::Done:
//					client->cOutGoingMutex->lock();
//					client->cOutGoingQueue->pop();
//					client->cOutGoingMutex->unlock();
//					break;
//				case sf::Socket::NotReady:
//					break;
//				case sf::Socket::Disconnected:
//					std::cout << "Client " << client->clientId << " disconnected while sending messages" << std::endl;
//					client->cConnected = false;
//					break;
//				case sf::Socket::Error:
//					break;
//				default:
//					break;
//				}
//				break;
//			case sf::Socket::Disconnected:
//				std::cout << "Client " << client->clientId << " disconnected while sending messages" << std::endl;
//				client->cConnected = false;
//				break;
//			case sf::Socket::Error:
//				break;
//			default:
//				break;
//			}
//		}
//		{
//			//Lock that unlocks when falling out of scope (Might be super heavy to run)
//			std::unique_lock<std::mutex> lock(client->cWorkMutex);
//			client->cFence->wait(lock, [client] {return client->cOutGoingQueue->size() > 0 || !*client->cThreadAlive; });
//		}
//	}
//}

//void Server::activateClientThread(std::shared_ptr<GameClientConnection> client)
//{
//	//client->m_selector.add(*client->cReceiverSocket);
//	client->setReceiverThread(std::make_shared<std::thread>(&Server::receiveMessage, this, client));
//
//	client->startSenderThread();
//
//	//client->m_selector.add(*client->cSenderSocket);
//	//client->cSenderThread = std::make_shared<std::thread>(&Server::sendMessageForThread, this, client);
//}

//bool Server::isAlive() const
//{
//	return m_alive;
//}