#include <winsock2.h>
#include <iostream>
#include <cassert>

#pragma comment(lib, "Ws2_32.lib")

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
	socketAddress.sin_addr.S_un.S_addr = INADDR_ANY;

	int bindResult = bind(tcpSocket, reinterpret_cast<sockaddr*>(&socketAddress), sizeof(socketAddress));
	assert(bindResult == 0 && "Bind failed!");

	int listenResult = listen(tcpSocket, SOMAXCONN);
	assert(listenResult == 0 && "Listen failed!");

	SOCKET clientSocket = accept(tcpSocket, nullptr, nullptr);
	assert(clientSocket != INVALID_SOCKET && "Client socket failed");

	char buffer[512];

	while (true)
	{
		int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
		if (bytesReceived > 0)
		{
			buffer[bytesReceived] = '\0';
			std::cout << "Client says: " << buffer << std::endl;
		}

		const char* reply = "Message received!\n";
		send(clientSocket, reply, strlen(reply), 0);
	}

	closesocket(clientSocket);
	closesocket(tcpSocket);
	WSACleanup();
}