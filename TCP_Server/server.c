#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 12345
#define MAX_CLIENTS 20
#define BUFFER_SIZE 1024

char history[100][BUFFER_SIZE];
int history_count = 0;

SOCKET clients[MAX_CLIENTS];
char usernames[MAX_CLIENTS][50];

CRITICAL_SECTION cs;

void add_history(char* message)
{
    if (history_count < 100)
    {
        strcpy(history[history_count], message);
        history_count++;
    }
}

void broadcast_message(char* message, SOCKET sender)
{
    EnterCriticalSection(&cs);

    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (clients[i] != 0 && clients[i] != sender)
        {
            send(clients[i], message, strlen(message), 0);
        }
    }

    LeaveCriticalSection(&cs);
}

DWORD WINAPI handle_client(LPVOID lpParam)
{
    SOCKET client_socket = *(SOCKET*)lpParam;

    char name[50];
    char buffer[BUFFER_SIZE];

    int recv_size = recv(client_socket, name, sizeof(name), 0);

    if (recv_size <= 0)
    {
        closesocket(client_socket);
        return 0;
    }

    name[recv_size] = '\0';

    int client_index = -1;

    EnterCriticalSection(&cs);

    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (clients[i] == 0)
        {
            clients[i] = client_socket;
            strcpy(usernames[i], name);
            client_index = i;
            break;
        }
    }

    LeaveCriticalSection(&cs);

    send(client_socket,
        "=====历史消息=====\n",
        strlen("=====历史消息=====\n"),
        0);

    for (int i = 0; i < history_count; i++)
    {
        send(client_socket,
            history[i],
            strlen(history[i]),
            0);
    }

    send(client_socket,
        "==================\n",
        strlen("==================\n"),
        0);

    sprintf(buffer, "%s 加入聊天室\n", name);

    printf("%s", buffer);

    broadcast_message(buffer, client_socket);

    while (1)
    {
        recv_size = recv(client_socket, buffer, BUFFER_SIZE, 0);

        if (recv_size <= 0)
        {
            break;
        }

        buffer[recv_size] = '\0';

        char message[1200];

        sprintf(message, "[%s]: %s", name, buffer);

        printf("%s", message);

        add_history(message);

        broadcast_message(message, client_socket);
    }

    closesocket(client_socket);

    EnterCriticalSection(&cs);

    clients[client_index] = 0;

    LeaveCriticalSection(&cs);

    sprintf(buffer, "%s 离开聊天室\n", name);

    printf("%s", buffer);

    broadcast_message(buffer, client_socket);

    return 0;
}

int main()
{
    WSADATA wsa;

    SOCKET server_socket;
    SOCKET client_socket;

    struct sockaddr_in server, client;

    int c;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    InitializeCriticalSection(&cs);

    server_socket = socket(AF_INET, SOCK_STREAM, 0);

    if (server_socket == INVALID_SOCKET)
    {
        printf("创建Socket失败\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(server_socket,
        (struct sockaddr*)&server,
        sizeof(server)) == SOCKET_ERROR)
    {
        printf("绑定失败\n");
        return 1;
    }

    listen(server_socket, 10);

    printf("=================================\n");
    printf(" TCP聊天室服务器启动成功\n");
    printf(" 监听端口: %d\n", PORT);
    printf("=================================\n");

    c = sizeof(struct sockaddr_in);

    while (1)
    {
        client_socket = accept(server_socket,
            (struct sockaddr*)&client,
            &c);

        if (client_socket == INVALID_SOCKET)
        {
            printf("客户端连接失败\n");
            continue;
        }

        printf("新客户端连接\n");

        HANDLE thread;

        SOCKET* new_sock = malloc(sizeof(SOCKET));

        *new_sock = client_socket;

        thread = CreateThread(
            NULL,
            0,
            handle_client,
            (LPVOID)new_sock,
            0,
            NULL
        );

        CloseHandle(thread);
    }

    closesocket(server_socket);

    WSACleanup();

    return 0;
}