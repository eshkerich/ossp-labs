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

int send_all(SOCKET sock, const char* buf, int len) {#define _WINSOCK_DEPRECATED_NO_WARNINGS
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

int main(int argc, char* argv[]) {
    const char* host = "127.0.0.1";
    int port = 20016;
    int array_size = 100;
    int student_id = 16;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--host") == 0 && i + 1 < argc) host = argv[++i];
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) port = atoi(argv[++i]);
        if (strcmp(argv[i], "--size") == 0 && i + 1 < argc) array_size = atoi(argv[++i]);
        if (strcmp(argv[i], "--id") == 0 && i + 1 < argc) student_id = atoi(argv[++i]);
    }

    if (array_size > MAX_ARRAY_SIZE) {
        printf("Error: array size exceeds %d\n", MAX_ARRAY_SIZE);
        return 1;
    }

    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, host, &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        printf("Connect failed: %d\n", WSAGetLastError());
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int seed = 1000 + student_id * 97;
    srand(seed);

    Payload* req = (Payload*)calloc(1, sizeof(Payload));
    req->type = MSG_TYPE_REQUEST;
    req->request_id = htonl(1);
    req->array_size = htonl(array_size);

    int32_t* local_arr = (int32_t*)malloc(array_size * sizeof(int32_t));
    for (int i = 0; i < array_size; i++) {
        local_arr[i] = (rand() % 2001) - 1000; 
        req->array[i] = htonl(local_arr[i]);
    }

    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);

    uint32_t req_size = offsetof(Payload, array) + (array_size * sizeof(int32_t));
    uint32_t net_req_size = htonl(req_size);
    
    send_all(sock, (char*)&net_req_size, 4);
    send_all(sock, (char*)req, req_size);
    
    log_event("CLIENT", student_id, host, port, "SEND", 1, "OK");

    uint32_t net_resp_size;
    if (recv_all(sock, (char*)&net_resp_size, 4) <= 0) {
        printf("Failed to receive response length\n");
        return 1;
    }

    Payload* resp = (Payload*)calloc(1, sizeof(Payload));
    if (recv_all(sock, (char*)resp, ntohl(net_resp_size)) <= 0) {
        printf("Failed to receive response body\n");
        return 1;
    }

    QueryPerformanceCounter(&end);
    double elapsed_ms = (double)(end.QuadPart - start.QuadPart) * 1000.0 / freq.QuadPart;

    if (resp->type == MSG_TYPE_ERROR) {
        printf("Server error: %s\n", resp->error_message);
    } else {
        log_event("CLIENT", student_id, host, port, "RECV", 1, "OK");
        
        int32_t* server_arr = (int32_t*)malloc(array_size * sizeof(int32_t));
        for (int i = 0; i < array_size; i++) {
            server_arr[i] = ntohl(resp->array[i]);
        }

        qsort(local_arr, array_size, sizeof(int32_t), compare_int32);
        int is_correct = (memcmp(local_arr, server_arr, array_size * sizeof(int32_t)) == 0);
        
        uint32_t dup_count = ntohl(resp->duplicate_count);
        
        printf("Size: %d, Time: %.3f ms, Correct: %s, Duplicates: %u\n", 
            array_size, elapsed_ms, is_correct ? "YES" : "NO", dup_count);
        
        FILE* f = fopen("data/results.csv", "a");
        if (!f) f = fopen("../data/results.csv", "a");
        if (!f) f = fopen("../../data/results.csv", "a");
        
        if (f) {
            fprintf(f, "%d,%.3f\n", array_size, elapsed_ms);
            fclose(f);
        } else {
            printf("Warning: Could not open data/results.csv for writing. Please check directory structure.\n");
        }
        free(server_arr);
    }

    free(req);
    free(resp);
    free(local_arr);
    closesocket(sock);
    WSACleanup();
    return 0;
}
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

int main(int argc, char* argv[]) {
    const char* host = "127.0.0.1";
    int port = 20016;
    int array_size = 100;
    int student_id = 16;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--host") == 0 && i + 1 < argc) host = argv[++i];
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) port = atoi(argv[++i]);
        if (strcmp(argv[i], "--size") == 0 && i + 1 < argc) array_size = atoi(argv[++i]);
        if (strcmp(argv[i], "--id") == 0 && i + 1 < argc) student_id = atoi(argv[++i]);
    }

    if (array_size > MAX_ARRAY_SIZE) {
        printf("Error: array size exceeds %d\n", MAX_ARRAY_SIZE);
        return 1;
    }

    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, host, &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        printf("Connect failed: %d\n", WSAGetLastError());
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int seed = 1000 + student_id * 97;
    srand(seed);

    Payload* req = (Payload*)calloc(1, sizeof(Payload));
    req->type = MSG_TYPE_REQUEST;
    req->request_id = htonl(1);
    req->array_size = htonl(array_size);

    int32_t* local_arr = (int32_t*)malloc(array_size * sizeof(int32_t));
    for (int i = 0; i < array_size; i++) {
        local_arr[i] = (rand() % 2001) - 1000;
        req->array[i] = htonl(local_arr[i]);
    }

    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);

    uint32_t req_size = offsetof(Payload, array) + (array_size * sizeof(int32_t));
    uint32_t net_req_size = htonl(req_size);
    
    send_all(sock, (char*)&net_req_size, 4);
    send_all(sock, (char*)req, req_size);
    
    log_event("CLIENT", student_id, host, port, "SEND", 1, "OK");

    uint32_t net_resp_size;
    if (recv_all(sock, (char*)&net_resp_size, 4) <= 0) {
        printf("Failed to receive response length\n");
        return 1;
    }

    Payload* resp = (Payload*)malloc(sizeof(Payload));
    recv_all(sock, (char*)resp, ntohl(net_resp_size));

    QueryPerformanceCounter(&end);
    double elapsed_ms = (double)(end.QuadPart - start.QuadPart) * 1000.0 / freq.QuadPart;

    if (resp->type == MSG_TYPE_ERROR) {
        printf("Server error: %s\n", resp->error_message);
    } else {
        log_event("CLIENT", student_id, host, port, "RECV", 1, "OK");
        
        int32_t* server_arr = (int32_t*)malloc(array_size * sizeof(int32_t));
        for (int i = 0; i < array_size; i++) {
            server_arr[i] = ntohl(resp->array[i]);
        }

        qsort(local_arr, array_size, sizeof(int32_t), compare_int32);
        int is_correct = (memcmp(local_arr, server_arr, array_size * sizeof(int32_t)) == 0);
        
        printf("Size: %d, Time: %.3f ms, Correct: %s, Duplicates: %u\n", 
            array_size, elapsed_ms, is_correct ? "YES" : "NO", ntohl(resp->duplicate_count));
        
        FILE* f = fopen("../../data/results.csv", "a");
        if (f) {
            fprintf(f, "%d,%.3f\n", array_size, elapsed_ms);
            fclose(f);
        }
        free(server_arr);
    }

    free(req);
    free(resp);
    free(local_arr);
    closesocket(sock);
    WSACleanup();
    return 0;
}
