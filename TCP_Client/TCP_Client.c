#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 12345
#define BUFFER_SIZE 1024

SOCKET sock;

DWORD WINAPI receive_message(LPVOID lpParam)
{
    char buffer[BUFFER_SIZE];

    while (1)
    {
        int recv_size = recv(sock, buffer, BUFFER_SIZE, 0);

        if (recv_size <= 0)
        {
            printf("与服务器断开连接\n");
            exit(0);
        }

        buffer[recv_size] = '\0';

        printf("%s", buffer);
    }

    return 0;
}

int main()
{
    WSADATA wsa;

    struct sockaddr_in server;

    char name[50];

    char message[BUFFER_SIZE];

    WSAStartup(MAKEWORD(2, 2), &wsa);

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock == INVALID_SOCKET)
    {
        printf("Socket创建失败\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr("127.0.0.1");
    server.sin_port = htons(PORT);

    if (connect(sock,
        (struct sockaddr*)&server,
        sizeof(server)) < 0)
    {
        printf("连接服务器失败\n");
        return 1;
    }

    printf("=================================\n");
    printf(" 成功连接聊天室\n");
    printf("=================================\n");

    printf("请输入用户名登录: ");

    fgets(name, sizeof(name), stdin);

    name[strcspn(name, "\n")] = 0;

    send(sock, name, strlen(name), 0);

    HANDLE recv_thread;

    recv_thread = CreateThread(
        NULL,
        0,
        receive_message,
        NULL,
        0,
        NULL
    );

    while (1)
    {
        fgets(message, BUFFER_SIZE, stdin);

        send(sock, message, strlen(message), 0);
    }

    closesocket(sock);

    WSACleanup();

    return 0;
}