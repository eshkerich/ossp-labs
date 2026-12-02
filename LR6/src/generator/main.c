#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    if (argc < 2) {
        printf("Использование: %s <low|medium|high>\n", argv[0]);
        return 1;
    }

    char* mode = argv[1];
    int alloc_size = 0;
    int loop_count = 0;

    if (strcmp(mode, "low") == 0) {
        alloc_size = 5 * 1024 * 1024; // 5 MB
        loop_count = 5000000;
    } else if (strcmp(mode, "medium") == 0) {
        alloc_size = 50 * 1024 * 1024; // 50 MB
        loop_count = 50000000;
    } else if (strcmp(mode, "high") == 0) {
        alloc_size = 100 * 1024 * 1024; // 100 MB
        loop_count = 200000000;
    } else {
        return 1;
    }

    printf("Запуск тестового процесса (Режим: %s). PID: %lu\n", mode, GetCurrentProcessId());
    
    char* mem = (char*)malloc(alloc_size);
    if (mem) {
        memset(mem, 1, alloc_size);
    }

    printf("Память выделена. Генерация нагрузки в течение 20 секунд...\n");

    for (int second = 0; second < 20; second++) {
        for (volatile int i = 0; i < (loop_count / 20); i++) {}
        Sleep(1000);
    }

    printf("Тестовый процесс успешно завершил работу.\n");
    if (mem) free(mem);
    return 0;
}
