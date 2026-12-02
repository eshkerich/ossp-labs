#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define NUM_REQUESTS 500
#define NUM_STAGES 3
#define WORKERS_PER_STAGE 2
#define NUM_QUEUES 4 

typedef struct {
    int id;
    uint64_t creation_time;
} Request;

typedef struct {
    Request* buffer;
    int capacity;
    int head;
    int tail;
    int count;
    CRITICAL_SECTION cs;
    HANDLE sem_items; 
    HANDLE sem_spaces; 
    volatile LONG64 total_block_time_ms; 
    volatile LONG max_queue_length;      
} BoundedQueue;

BoundedQueue queues[NUM_QUEUES];
volatile LONG total_completed = 0;
volatile LONG invariant_violations = 0;
uint64_t start_time;
uint64_t freq;

uint64_t get_time_ms() {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (now.QuadPart - start_time) * 1000 / freq;
}

void init_queue(BoundedQueue* q, int capacity) {
    q->buffer = (Request*)malloc(capacity * sizeof(Request));
    q->capacity = capacity;
    q->head = 0;
    q->tail = 0;
    q->count = 0;
    InitializeCriticalSection(&q->cs);
    
    q->sem_spaces = CreateSemaphore(NULL, capacity, capacity, NULL);
    q->sem_items = CreateSemaphore(NULL, 0, capacity, NULL);
    
    q->total_block_time_ms = 0;
    q->max_queue_length = 0;
}

void push_queue(BoundedQueue* q, Request req) {
    uint64_t t_start = get_time_ms();
    
    WaitForSingleObject(q->sem_spaces, INFINITE);
    
    uint64_t t_end = get_time_ms();
    InterlockedAdd64(&q->total_block_time_ms, t_end - t_start);

    EnterCriticalSection(&q->cs);
    
    if (q->count >= q->capacity) {
        InterlockedIncrement(&invariant_violations);
    }
    
    q->buffer[q->tail] = req;
    q->tail = (q->tail + 1) % q->capacity;
    q->count++;
    
    if (q->count > q->max_queue_length) {
        q->max_queue_length = q->count;
    }
    
    LeaveCriticalSection(&q->cs);
    
    ReleaseSemaphore(q->sem_items, 1, NULL);
}

Request pop_queue(BoundedQueue* q) {
    uint64_t t_start = get_time_ms();
    
    WaitForSingleObject(q->sem_items, INFINITE);
    
    uint64_t t_end = get_time_ms();
    InterlockedAdd64(&q->total_block_time_ms, t_end - t_start);

    EnterCriticalSection(&q->cs);
    
    Request req = q->buffer[q->head];
    q->head = (q->head + 1) % q->capacity;
    q->count--;
    
    LeaveCriticalSection(&q->cs);
    
    ReleaseSemaphore(q->sem_spaces, 1, NULL);
    
    return req;
}

DWORD WINAPI generator_thread(LPVOID lpParam) {
    for (int i = 0; i < NUM_REQUESTS; i++) {
        Request req;
        req.id = i;
        req.creation_time = get_time_ms();
        push_queue(&queues[0], req);
        Sleep(1); 
    }
    return 0;
}

DWORD WINAPI worker_thread(LPVOID lpParam) {
    int stage_idx = (int)(intptr_t)lpParam;
    int in_q_idx = stage_idx;
    int out_q_idx = stage_idx + 1;
    
    while (1) {
        Request req = pop_queue(&queues[in_q_idx]);
        
        if (req.id == -1) {
            push_queue(&queues[out_q_idx], req);
            break;
        }
        
        Sleep(2 + rand() % 4); 
        
        push_queue(&queues[out_q_idx], req);
    }
    return 0;
}

DWORD WINAPI collector_thread(LPVOID lpParam) {
    while (1) {
        Request req = pop_queue(&queues[NUM_QUEUES - 1]);
        if (req.id == -1) break;
        
        InterlockedIncrement(&total_completed);
    }
    return 0;
}

int main(int argc, char* argv[]) {
    int queue_capacity = 4;
    if (argc > 1) {
        queue_capacity = atoi(argv[1]);
    }
    
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    freq = f.QuadPart;
    LARGE_INTEGER s;
    QueryPerformanceCounter(&s);
    start_time = s.QuadPart;

    printf("Starting experiment with Queue Capacity: %d\n", queue_capacity);
    
    for (int i = 0; i < NUM_QUEUES; i++) {
        init_queue(&queues[i], queue_capacity);
    }

    HANDLE threads[1 + NUM_STAGES * WORKERS_PER_STAGE + 1];
    int thread_count = 0;

    threads[thread_count++] = CreateThread(NULL, 0, generator_thread, NULL, 0, NULL);

    for (int i = 0; i < NUM_STAGES; i++) {
        for (int j = 0; j < WORKERS_PER_STAGE; j++) {
            threads[thread_count++] = CreateThread(NULL, 0, worker_thread, (LPVOID)(intptr_t)i, 0, NULL);
        }
    }

    threads[thread_count++] = CreateThread(NULL, 0, collector_thread, NULL, 0, NULL);

    WaitForSingleObject(threads[0], INFINITE);

    for (int i = 0; i < WORKERS_PER_STAGE; i++) {
        Request poison = { -1, 0 };
        push_queue(&queues[0], poison);
    }

    WaitForMultipleObjects(thread_count, threads, TRUE, INFINITE);

    uint64_t end_time = get_time_ms();
    uint64_t total_time = end_time;

    printf("\n--- Results ---\n");
    printf("Total Time: %llu ms\n", total_time);
    printf("Throughput: %.2f requests/sec\n", (double)total_completed / (total_time / 1000.0));
    printf("Completed Requests: %ld / %d\n", total_completed, NUM_REQUESTS);
    printf("Invariant Violations: %ld\n", invariant_violations);
    
    long long total_block = 0;
    for(int i=0; i<NUM_QUEUES; i++) {
        total_block += queues[i].total_block_time_ms;
        printf("Queue %d - Max Length: %ld, Block Time: %lld ms\n", 
            i, queues[i].max_queue_length, queues[i].total_block_time_ms);
    }
    printf("Total Block Time (All Queues): %lld ms\n", total_block);

    for (int i = 0; i < NUM_QUEUES; i++) {
        DeleteCriticalSection(&queues[i].cs);
        CloseHandle(queues[i].sem_items);
        CloseHandle(queues[i].sem_spaces);
        free(queues[i].buffer);
    }
    for (int i = 0; i < thread_count; i++) {
        CloseHandle(threads[i]);
    }

    return 0;
}
