#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#pragma comment(lib, "psapi.lib")

void log_event(const char* action, const char* details, DWORD status) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    printf("[%02d:%02d:%02d.%03d] %s %s status=%lu\n", 
        st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, action, details, status);
}

void print_windows_error(const char* function_name, DWORD error_code) {
    LPVOID lpMsgBuf;
    FormatMessage(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, error_code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPTSTR)&lpMsgBuf, 0, NULL
    );
    printf("Ошибка в %s. Код: %lu. Описание: %s\n", function_name, error_code, (char*)lpMsgBuf);
    LocalFree(lpMsgBuf);
}

ULONGLONG get_process_uptime(HANDLE hProcess) {
    FILETIME ftCreation, ftExit, ftKernel, ftUser, ftNow;
    if (GetProcessTimes(hProcess, &ftCreation, &ftExit, &ftKernel, &ftUser)) {
        GetSystemTimeAsFileTime(&ftNow);
        ULARGE_INTEGER creation, now;
        creation.LowPart = ftCreation.dwLowDateTime;
        creation.HighPart = ftCreation.dwHighDateTime;
        now.LowPart = ftNow.dwLowDateTime;
        now.HighPart = ftNow.dwHighDateTime;
        return (now.QuadPart - creation.QuadPart) / 10000000ULL;
    }
    return 0;
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    
    if (argc < 4) {
        printf("Использование: %s <Имя_процесса.exe или PID> <Интервал_мс> <Количество_измерений>\n", argv[0]);
        printf("Пример: %s notepad.exe 1000 5\n", argv[0]);
        return 1;
    }

    char* target = argv[1];
    int interval_ms = atoi(argv[2]);
    int max_count = atoi(argv[3]);
    DWORD target_pid = 0;

    if (isdigit((unsigned char)target[0])) {
        target_pid = (DWORD)atoi(target);
    }

    printf("Начало мониторинга. Цель: %s, Интервал: %d мс, Измерений: %d\n", target, interval_ms, max_count);

    for (int i = 0; i < max_count; i++) {
        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE) {
            print_windows_error("CreateToolhelp32Snapshot", GetLastError());
            return 1;
        }

        PROCESSENTRY32 pe32;
        pe32.dwSize = sizeof(PROCESSENTRY32);
        BOOL found = FALSE;
        DWORD current_pid = 0;
        DWORD thread_count = 0;

        if (Process32First(hSnapshot, &pe32)) {
            do {
                if ((target_pid != 0 && pe32.th32ProcessID == target_pid) || 
                    (target_pid == 0 && _stricmp(pe32.szExeFile, target) == 0)) {
                    found = TRUE;
                    current_pid = pe32.th32ProcessID;
                    thread_count = pe32.cntThreads;
                    break;
                }
            } while (Process32Next(hSnapshot, &pe32));
        }
        CloseHandle(hSnapshot);

        if (!found) {
            log_event("PROCESS_FIND", target, ERROR_NOT_FOUND);
            printf("Процесс не найден. Возможно, он завершился.\n");
            break;
        }

        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, current_pid);
        if (hProcess == NULL) {
            DWORD err = GetLastError();
            if (err == ERROR_ACCESS_DENIED) {
                log_event("PROCESS_OPEN", "ACCESS_DENIED", err);
                printf("Отказано в доступе к процессу PID %lu (защищенный процесс).\n", current_pid);
            } else {
                log_event("PROCESS_OPEN", "FAILED", err);
                print_windows_error("OpenProcess", err);
            }
            Sleep(interval_ms);
            continue;
        }

        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc))) {
            ULONGLONG uptime = get_process_uptime(hProcess);
            
            printf("--------------------------------------------------\n");
            printf("PID: %lu | Имя: %s\n", current_pid, pe32.szExeFile);
            printf("Память (Working Set): %.2f MB\n", (double)pmc.WorkingSetSize / (1024 * 1024));
            printf("Потоков: %lu\n", thread_count);
            printf("Время работы: %llu сек.\n", uptime);
            
            log_event("PROCESS_INFO", pe32.szExeFile, 0);
        } else {
            log_event("GET_MEMORY", "FAILED", GetLastError());
            print_windows_error("GetProcessMemoryInfo", GetLastError());
        }

        CloseHandle(hProcess);
        Sleep(interval_ms);
    }

    log_event("MONITOR", "FINISHED", 0);
    return 0;
}
