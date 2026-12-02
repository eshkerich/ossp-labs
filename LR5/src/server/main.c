#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../common/protocol.h"

#pragma comment(lib, "ws2_32.lib")

int send_all(SOCKET sock, const char* buf, int len) {
    int total = 0;
    while (total < len) {
        int sent = send(sock, buf + total, len - total, 0);
        if (sent == SOCKET_ERROR) return SOCKET_ERROR;
        total += sent;
    }
    return total;
}

int recv_all(SOCKET sock, char* buf, int len) {
    int total = 0;
    while (total < len) {
        int recvd = recv(sock, buf + total, len - total, 0);
        if (recvd <= 0) return recvd;
        total += recvd;
    }
    return total;
}

void log_event(const char* role, int client_id, const char* ip, int port, const char* op, int req_id, const char* result) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char time_str[26];
    strftime(time_str, 26, "%H:%M:%S", tm_info);
    printf("[%s] %s id=%d ip=%s port=%d op=%s reqId=%d result=%s\n", 
        time_str, role, client_id, ip, port, op, req_id, result);
}

int compare_int32(const void* a, const void* b) {
    int32_t arg1 = *(const int32_t*)a;
    int32_t arg2 = *(const int32_t*)b;
    if (arg1 < arg2) return -1;
    if (arg1 > arg2) return 1;
    return 0;
}

DWORD WINAPI client_thread(LPVOID lpParam) {
    SOCKET client_sock = (SOCKET)lpParam;
    struct sockaddr_in client_addr;
    int addr_len = sizeof(client_addr);
    getpeername(client_sock, (struct sockaddr*)&client_addr, &addr_len);
    char* client_ip = inet_ntoa(client_addr.sin_addr);
    int client_port = ntohs(client_addr.sin_port);

    log_event("SERVER", 0, client_ip, client_port, "CLIENT_CONNECTED", 0, "OK");

    while (1) {
        uint32_t net_len;
        int res = recv_all(client_sock, (char*)&net_len, 4);
        if (res <= 0) break;

        uint32_t payload_len = ntohl(net_len);
        if (payload_len > sizeof(Payload)) {
            log_event("SERVER", 0, client_ip, client_port, "RECV", 0, "ERR_TOO_LARGE");
            break;
        }

        Payload* req = (Payload*)malloc(sizeof(Payload));
        res = recv_all(client_sock, (char*)req, payload_len);
        if (res <= 0) {
            free(req);
            break;
        }

        if (req->type != MSG_TYPE_REQUEST) {
            log_event("SERVER", 0, client_ip, client_port, "RECV", ntohl(req->request_id), "ERR_INVALID_TYPE");
            free(req);
            continue;
        }

        uint32_t req_id = ntohl(req->request_id);
        uint32_t size = ntohl(req->array_size);
        
        log_event("SERVER", 0, client_ip, client_port, "RECV", req_id, "OK");

        Payload* resp = (Payload*)calloc(1, sizeof(Payload));
        resp->type = MSG_TYPE_RESPONSE;
        resp->request_id = req->request_id;

        if (size > MAX_ARRAY_SIZE) {
            resp->type = MSG_TYPE_ERROR;
            strcpy(resp->error_message, "Array size exceeds maximum limit");
            log_event("SERVER", 0, client_ip, client_port, "PROCESS", req_id, "ERR_SIZE");
        } else {
            resp->array_size = req->array_size;
            for (uint32_t i = 0; i < size; i++) {
                resp->array[i] = ntohl(req->array[i]);
            }

            qsort(resp->array, size, sizeof(int32_t), compare_int32);

            int dup_count = 0;
            for (uint32_t i = 1; i < size; i++) {
                if (resp->array[i] == resp->array[i-1]) {
                    dup_count++;
                    while (i < size && resp->array[i] == resp->array[i-1]) i++;
                }
            }
            resp->duplicate_count = htonl(dup_count);

            for (uint32_t i = 0; i < size; i++) {
                resp->array[i] = htonl(resp->array[i]);
            }
            log_event("SERVER", 0, client_ip, client_port, "PROCESS", req_id, "OK");
        }

        uint32_t resp_size = (resp->type == MSG_TYPE_ERROR) ? 
            offsetof(Payload, error_message) + strlen(resp->error_message) + 1 : 
            offsetof(Payload, duplicate_count) + sizeof(uint32_t) + (size * sizeof(int32_t));
        
        uint32_t net_resp_size = htonl(resp_size);
        send_all(client_sock, (char*)&net_resp_size, 4);
        send_all(client_sock, (char*)resp, resp_size);

        log_event("SERVER", 0, client_ip, client_port, "SEND", req_id, "OK");

        free(req);
        free(resp);
    }

    log_event("SERVER", 0, client_ip, client_port, "CLIENT_DISCONNECTED", 0, "OK");
    closesocket(client_sock);
    return 0;
}

int main(int argc, char* argv[]) {
    int port = 20016;
    const char* host = "127.0.0.1";
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) port = atoi(argv[++i]);
        if (strcmp(argv[i], "--host") == 0 && i + 1 < argc) host = argv[++i];
    }

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("WSAStartup failed.\n");
        return 1;
    }

    SOCKET listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_sock == INVALID_SOCKET) {
        printf("Socket creation failed: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, host, &server_addr.sin_addr);

    if (bind(listen_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        printf("Bind failed: %d\n", WSAGetLastError());
        closesocket(listen_sock);
        WSACleanup();
        return 1;
    }

    if (listen(listen_sock, SOMAXCONN) == SOCKET_ERROR) {
        printf("Listen failed: %d\n", WSAGetLastError());
        closesocket(listen_sock);
        WSACleanup();
        return 1;
    }

    log_event("SERVER", 0, host, port, "SERVER_START", 0, "OK");

    while (1) {
        SOCKET client_sock = accept(listen_sock, NULL, NULL);
        if (client_sock == INVALID_SOCKET) continue;
        
        DWORD timeout = 5000;
        setsockopt(client_sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

        CreateThread(NULL, 0, client_thread, (LPVOID)client_sock, 0, NULL);
    }

    closesocket(listen_sock);
    WSACleanup();
    return 0;
}
