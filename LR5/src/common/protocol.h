#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#pragma pack(push, 1)

#define MSG_TYPE_REQUEST  1
#define MSG_TYPE_RESPONSE 2
#define MSG_TYPE_ERROR    3

#define MAX_ARRAY_SIZE 5000
#define ERROR_MSG_SIZE 256

typedef struct {
    uint8_t type;           
    uint32_t request_id;    
    uint32_t array_size;    
    uint32_t duplicate_count; 
    uint32_t server_process_time_us; 
    char error_message[ERROR_MSG_SIZE]; 
    int32_t array[MAX_ARRAY_SIZE]; 
} Payload;

#pragma pack(pop)

#endif // PROTOCOL_H
