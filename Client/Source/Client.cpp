#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>

#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <imgui.h>
#include <backends\imgui_impl_glfw.h>
#include <backends\imgui_impl_opengl3.h>

#pragma comment(lib, "Ws2_32.lib")

#define DEFAULT_PORT = "27015"

static std::mutex ChatMutex;

struct ChatMessage
{
    std::string Sender;
    std::string Message;
};
static std::vector<ChatMessage> s_ChatMessages;

void UpdateChatMessages(char* buffer)
{
    s_ChatMessages.clear();

    std::string sender;
    std::string message;
    bool readingSender = true;
    for (int i = 0; i < strlen(buffer); i++)
    {
        if (readingSender)
        {
            if (buffer[i] != ':')
            {
                sender += buffer[i];
            }
            else
            {
                readingSender = false;
            }
        }
        else
        {
            if (buffer[i] != '|')
            {
                message += buffer[i];
            }
            else
            {
                std::lock_guard<std::mutex> lock(ChatMutex);
                s_ChatMessages.emplace_back(sender, message);
                sender = std::string();
                message = std::string();
                readingSender = true;
            }
        }
    }
}

int main()
{
	if (!glfwInit()) return -1;

	// OpenGL 3.3 Core
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(800, 600, "Chat Client", nullptr, nullptr);
	if (!window) return -1;

	glfwMakeContextCurrent(window);
	glfwSwapInterval(0);

	// --- Initialize GLAD ---
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cerr << "Failed to initialize GLAD!" << std::endl;
		return -1;
	}

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // Initialize tcp

    WSADATA wsaData;
    int status = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (status != 0) {
        std::cerr << "WSAStartup failed: " << status << std::endl;
        return 1;
    }

    addrinfo hints;
    addrinfo* result = nullptr;

    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    if (int errorCode = getaddrinfo("127.0.0.1", "12345", &hints, &result) != 0)
    {
        std::cout << "getaddrinfo failed: " << errorCode << std::endl;
        WSACleanup();
        return 1;
    }

    SOCKET clientSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed: " << WSAGetLastError() << std::endl;
        freeaddrinfo(result);
        WSACleanup();
        return 1;
    }

    if (connect(clientSocket, result->ai_addr, (int)result->ai_addrlen) == SOCKET_ERROR) {
        std::cerr << "Failed to connect: " << WSAGetLastError() << std::endl;
        closesocket(clientSocket);
        freeaddrinfo(result);
        WSACleanup();
        return 1;
    }
    freeaddrinfo(result);
    std::cout << "Connected to server! Type messages below:" << std::endl;


    std::thread receiveThread([&clientSocket]
	{
		char buffer[4096];
		while (true)
		{
			int bytes = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
            if (bytes > 0)
            {
                buffer[bytes] = '\0';
                UpdateChatMessages(buffer);
            }
            else
                break;
		}
    });
    
    char inputBuffer[256] = "";

   
    while (!glfwWindowShouldClose(window))
    {
		glfwPollEvents();


        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Chat Window");

        // Conversation
        ImGui::BeginChild("ScrollingFrame", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()), true);
        std::lock_guard<std::mutex> lock(ChatMutex);
        for (const auto& msg : s_ChatMessages)
        {
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "%s:", msg.Sender.c_str());
            ImGui::SameLine();
            ImGui::TextWrapped("%s", msg.Message.c_str());
        }
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
            ImGui::SetScrollHereY(1.0f);
        ImGui::EndChild();

        // Input box
        ImGui::PushItemWidth(-1);
        if (ImGui::InputText("##Input", inputBuffer, IM_ARRAYSIZE(inputBuffer), ImGuiInputTextFlags_EnterReturnsTrue))
        {
            std::string sender = "Me";
            std::string message = std::string(inputBuffer);

            std::string chatData = sender + ":" + message;
            send(clientSocket, chatData.c_str(), chatData.size(), 0);
            //s_ChatMessages.emplace_back("Me", inputBuffer);
            inputBuffer[0] = '\0';
        }
        ImGui::PopItemWidth();

        ImGui::End();

        ImGui::Render();
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
		glfwSwapBuffers(window);
    }

    if (receiveThread.joinable())
        receiveThread.join();

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}
