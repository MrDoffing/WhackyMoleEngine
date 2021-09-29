#include "pch.h"
#include "Client.h"
#include "ErrorLogger.h"

Client Client::m_this;

Client* Client::getInstance()
{
	return &m_this;
}

void Client::handlePackages()
{
	while (receivedPackets.size())
	{
		sf::Packet incomingPacket = receivedPackets.front();
		//std::string incString;
		SnapShot ss;
		incomingPacket >> ss;

		//if(ss.playerData.size() > 0)
			//ErrorLogger::logFloat3("Float3: ", ss.playerData.at(0).positions);

		std::cout << ss.chatMessage << std::endl;

		//Handle the incoming package
		if (ss.chatMessage.substr(0, 11) == "Client ID: ")
		{
			m_clientId = std::stoi(ss.chatMessage.substr(11, ss.chatMessage.size()));
		}
		else if (ss.chatMessage.substr(0, 10) == "Lobby ID: ")
		{
			m_lobbyId = std::stoi(ss.chatMessage.substr(10, ss.chatMessage.size()));
			std::string temp = "Joined lobby " + std::to_string(m_lobbyId) + "\n";
			m_chatText.append(temp);
		}
		else
		{
			//Assumed to be a snapshot
			m_chatText.append(ss.chatMessage);
		}

		receivedPackets.pop_front();
	}
}

void Client::receivePackage()
{
	sf::Packet packet;
	if (m_connected)
	{
		sf::Socket::Status status = m_socket.receive(packet);

		switch (status)
		{
		case sf::Socket::Done:
			std::cout << "Packet received" << std::endl;
			receivedPackets.push_back(packet);
			break;
		case sf::Socket::NotReady:
			//std::cout << "Packet receiving error: Not ready" << std::endl;
			break;
		case sf::Socket::Partial:
			std::cout << "Packet receiving error: Partial" << std::endl;
			break;
		case sf::Socket::Disconnected:
			std::cout << "Packet receiving error: Disconnected" << std::endl;
			m_socket.disconnect();
			m_connected = false;
			break;
		case sf::Socket::Error:
			std::cout << "Packet receiving error: Error" << std::endl;
			break;
		default:
			std::cout << "Unhandled packet" << std::endl;
			break;
		}
	}
}

sf::Socket::Status Client::sendString(std::string str)
{
	if (!str.size())
	{
		return sf::Socket::Status::Error;
	}
	sf::Packet packet;
	sf::Socket::Status status;
	ChatMessage chatMsg;
	chatMsg.timeStamp = convertNowToString();
	chatMsg.stringMsg = str;

	ClientToServerMessage csm;
	csm.iLobby = m_lobbyId;
	csm.chatMessage = chatMsg;
	csm.clientId = m_clientId;

	packet << csm;

	status = m_socket.send(packet);

	switch (status)
	{
	case sf::Socket::Done:
		std::cout << "Packet sent!" << std::endl;
		break;
	case sf::Socket::NotReady:
		std::cout << "Error while sending packet, Not ready" << std::endl;
		break;
	case sf::Socket::Partial:
		std::cout << "Error packet sent partially" << std::endl;
		break;
	case sf::Socket::Disconnected:
		std::cout << "Error disconnected from server" << std::endl;
		m_socket.disconnect();
		m_connected = false;
		break;
	case sf::Socket::Error:
		std::cout << "Error sending packet to server" << std::endl;
		break;
	default:
		std::cout << "Unhandled error while sending string" << std::endl;
		break;
	}
	return status;
}

sf::Socket::Status Client::sendClientToServer(ClientToServerMessage csm)
{
	sf::Packet packet;
	sf::Socket::Status status;

	packet << csm;

	status = m_socket.send(packet);

	switch (status)
	{
	case sf::Socket::Done:
		std::cout << "Packet sent!" << std::endl;
		break;
	case sf::Socket::NotReady:
		std::cout << "Error while sending packet, Not ready" << std::endl;
		break;
	case sf::Socket::Partial:
		std::cout << "Error packet sent partially" << std::endl;
		break;
	case sf::Socket::Disconnected:
		std::cout << "Error disconnected from server" << std::endl;
		m_socket.disconnect();
		m_connected = false;
		break;
	case sf::Socket::Error:
		std::cout << "Error sending packet to server" << std::endl;
		break;
	default:
		std::cout << "Unhandled error while sending string" << std::endl;
		break;
	}
	return status;
}

bool Client::attemptConnection()
{
	m_connectionMutex.lock();
	if (m_attemptingConnection)
	{
		//We are already attempting a connection
		m_connectionMutex.unlock();
		return false;
	}
	else
	{
		//Attempt connection
		m_attemptingConnection = true;
		m_connectionMutex.unlock();

		m_socket.setBlocking(true);
		sf::Socket::Status status = m_socket.connect("79.138.39.73", 25565); //79.138.39.73  //192.168.0.14
		switch (status)
		{
		case sf::Socket::Done:
			m_connected = true;
			m_socket.setBlocking(false);
			std::cout << "Connected to server" << std::endl;
			m_chatText.append("Connected to server\n");
			return true;
			break;
		case sf::Socket::NotReady:
			m_attemptingConnection = false;
			break;
		case sf::Socket::Partial:
			std::cout << "Only partial connection to server: " << std::endl;
			m_attemptingConnection = false;
			m_socket.disconnect();
			break;
		case sf::Socket::Disconnected:
			std::cout << "Disconnected while connecting to server: " << std::endl;
			m_attemptingConnection = false;
			m_socket.disconnect();
			break;
		case sf::Socket::Error:
			std::cout << "Error connecting to server: " << std::endl;
			m_attemptingConnection = false;
			m_socket.disconnect();
			break;
		default:
			break;
		}
	}
	return false;
}

sf::Socket::Status Client::SendArray(std::string str)
{
	std::vector<ClientToServerMessage> arrayMsg;

	if (!str.size())
	{
		return sf::Socket::Status::Error;
	}
	sf::Packet packet;
	sf::Socket::Status status;
	ChatMessage chatMsg;
	chatMsg.timeStamp = convertNowToString();
	chatMsg.stringMsg = str;

	ClientToServerMessage csm;
	csm.iLobby = m_lobbyId;
	csm.chatMessage = chatMsg;
	csm.clientId = m_clientId;


	arrayMsg.push_back(csm);

	packet << arrayMsg;

	status = m_socket.send(packet);

	switch (status)
	{
	case sf::Socket::Done:
		std::cout << "Packet sent!" << std::endl;
		break;
	case sf::Socket::NotReady:
		std::cout << "Error while sending packet, Not ready" << std::endl;
		break;
	case sf::Socket::Partial:
		std::cout << "Error packet sent partially" << std::endl;
		break;
	case sf::Socket::Disconnected:
		std::cout << "Error disconnected from server" << std::endl;
		m_socket.disconnect();
		m_connected = false;
		break;
	case sf::Socket::Error:
		std::cout << "Error sending packet to server" << std::endl;
		break;
	default:
		std::cout << "Unhandled error while sending string" << std::endl;
		break;
	}
	return status;
}

void Client::imguiProperties()
{
	static std::string inputStr = "";
	if (ImGui::Begin("Server Chat Window", NULL, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::InputTextMultiline("#420", &m_chatText, ImVec2(300, 250), ImGuiInputTextFlags_ReadOnly);
		ImGui::SetNextItemWidth(200);
		ImGui::InputText("##69", &inputStr, ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(50);
		if (ImGui::Button("Send") && m_connected)
		{
			ChatMessage cm;
			cm.stringMsg = inputStr;
			cm.timeStamp = convertNowToString();

			ClientToServerMessage csm;
			csm.chatMessage = cm;
			csm.iLobby = m_lobbyId;
			csm.clientId = m_clientId;

			sendClientToServer(csm);
			//sendString(inputStr);
			//SendArray(inputStr);
			inputStr.clear();
		}
	}
	ImGui::End();
}

void Client::initialize()
{

}

Client::Client()
{
	m_clientId = NULL;
	m_connected = false;
	m_chatText.clear();
	m_chatText.append("Client initialised\n");
}

Client::~Client()
{
	m_socket.disconnect();
}

void Client::run()
{
	//ThreadPool* tp = ThreadPool::getInstance();

	if (!m_connected)
	{
		m_connected = attemptConnection();
	}
	if (m_connected) //Dont else this as the two if statements can happen simultaneously
	{
		//tp->queue([this] {
		receivePackage();
		//});

		//tp->queue([this] {
		handlePackages();
		//	});
	}
}

//Laptop 14
//Desktop 25