#include "pch.h"
#include "Client.h"

void Client::handlePackages()
{
	while (receivedPackets.size())
	{
		sf::Packet incomingPacket = receivedPackets.front();

		std::string incomingString;

		incomingPacket >> incomingString;

		if (std::strcmp(incomingString.c_str(), "Hello client!") == 0)
		{
			std::cout << incomingString.c_str() << std::endl;

			sendString("Hello server!");
		}
		else if (std::strcmp(incomingString.c_str(), "ping") == 0)
		{
			sendString("pong");

			std::cout << "pong" << std::endl;
		}
		else
		{
			std::cout << "Unhandled package" << std::endl;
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
	sf::Packet packet;
	sf::Socket::Status status;
	ChatMessage chatMsg;
	chatMsg.timeStamp = convertNowToString();
	chatMsg.stringMsg = str;

	ClientToServerMessage csm;
	csm.iLobby = UINT8_MAX;
	csm.nrChatMessages++;
	csm.chatMessage = chatMsg;

	packet << csm;

	status = m_socket.send(packet);

	if (status != sf::Socket::Status::Done)
	{
		std::cout << "Failed sending packet." << std::endl;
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
			sendString(inputStr);
			inputStr.clear();
		}
	}
	ImGui::End();
}

Client::Client()
{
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
		m_socket.setBlocking(false);
		sf::Socket::Status status = m_socket.connect("192.168.0.14", 25565);
		switch (status)
		{
		case sf::Socket::Done:
			m_connected = true;
			m_socket.setBlocking(false);
			std::cout << "Connected to server" << std::endl;
			m_chatText.append("Connected to server\n");
			break;
		case sf::Socket::NotReady:
			break;
		case sf::Socket::Partial:
			std::cout << "Only partial connection to server: " << std::endl;
			break;
		case sf::Socket::Disconnected:
			std::cout << "Disconnected while connecting to server: " << std::endl;

			break;
		case sf::Socket::Error:
			std::cout << "Error connecting to server: " << std::endl;
			break;
		default:
			break;
		}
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