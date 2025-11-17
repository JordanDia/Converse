#include <winsock2.h>
#include <iostream>
#include <vector>
#include <cassert>

#pragma comment(lib, "Ws2_32.lib")


struct ChatMessage
{
	std::string Sender;
	std::string Message;
};
static std::vector<ChatMessage> s_ChatMessages;

static char* ConvertChatMessagesToBuffer()
{
	std::string result;
	int index = 0;
	for (const auto& chatMessage : s_ChatMessages)
	{
		std::string combined = chatMessage.Sender + ":" + chatMessage.Message + '|';
		result += combined;
	}

	char* buffer = new char[result.size() + 1];
	strcpy(buffer, result.c_str());
	return buffer;
}


int main()
{
	WSADATA wsaData;
	int status = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (status != 0)
	{
		int error = WSAGetLastError();
		std::cout << "Error Code: " << error << std::endl;
		return error;
	}

	SOCKET tcpSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	assert(tcpSocket != INVALID_SOCKET && "tcpSocket is invalid!");

	sockaddr_in socketAddress{};
	socketAddress.sin_family = AF_INET;
	socketAddress.sin_port = htons(12345);
	socketAddress.sin_addr.S_un.S_addr = inet_addr("127.0.0.1");

	int bindResult = bind(tcpSocket, reinterpret_cast<sockaddr*>(&socketAddress), sizeof(socketAddress));
	assert(bindResult == 0 && "Bind failed!");

	int listenResult = listen(tcpSocket, SOMAXCONN);
	assert(listenResult == 0 && "Listen failed!");

	SOCKET clientSocket = accept(tcpSocket, nullptr, nullptr);
	assert(clientSocket != INVALID_SOCKET && "Client socket failed");

	std::cout << "Client has connected!" << std::endl;

	char buffer[512];

	while (true)
	{
		int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
		if (bytesReceived > 0)
		{
			buffer[bytesReceived] = '\0';

			std::string chatData = std::string(buffer);
			size_t separatorPos = chatData.find(':');

			if (separatorPos != std::string::npos)
			{
				// Add message to chat log
				std::string sender = chatData.substr(0, separatorPos);
				std::string message = chatData.substr(separatorPos + 1);
				std::cout << "Client says: " << message << std::endl;
				s_ChatMessages.emplace_back(sender, message);
			}

		}
		else if (bytesReceived == 0)
		{
			std::cout << "Client disconnected!" << std::endl;
			break;
		}
		else if (bytesReceived == SOCKET_ERROR)
		{
			std::cerr << "recv failed: " << WSAGetLastError() << std::endl;
			break;
		}

		// Send chat log back to clients so they can update

		char* chatMessagesBuffer = ConvertChatMessagesToBuffer();

		int sent = send(clientSocket, chatMessagesBuffer, strlen(chatMessagesBuffer), 0);
		if (sent == SOCKET_ERROR)
			std::cerr << "send failed: " << WSAGetLastError() << std::endl;

		delete[] chatMessagesBuffer;
	}

	closesocket(clientSocket);
	closesocket(tcpSocket);
	WSACleanup();
}