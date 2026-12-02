# Лабораторная работа №6. Вариант 16. Монитор ресурсов процессов

## Назначение программы
Утилита предназначена для просмотра процессов текущего пользователя и доступных системных сведений. Позволяет выбрать процесс (по имени или PID) и периодически отслеживать его потребление памяти, количество потоков и время работы. В комплект также входит тестовый генератор нагрузки для проведения экспериментов.

## Используемые Windows API
- `CreateToolhelp32Snapshot()`, `Process32First()`, `Process32Next()` — для получения списка процессов.
- `OpenProcess()` — для получения дескриптора процесса.
- `GetProcessMemoryInfo()` — для получения информации об используемой памяти (Working Set).
- `GetProcessTimes()` — для вычисления времени работы процесса (Uptime).
- `SetConsoleOutputCP()`, `SetConsoleCP()` — для корректного вывода кириллицы в консоль Windows.

## Требования к среде разработки
- Компилятор C (MinGW/GCC или MSVC).
- Python 3.x (для построения графиков).
- Библиотеки Python: `pandas`, `matplotlib` (устанавливаются в виртуальное окружение).

## Порядок сборки
```bash
# Сборка утилиты мониторинга
gcc src/monitor/main.c -o src/monitor/monitor.exe -lpsapi
# Сборка генератора нагрузки
gcc src/generator/main.c -o src/generator/generator.exe
```
```mermaid
graph TD
    A[Запуск monitor.exe] --> B{Парсинг аргументов}
    B --> |Нет аргументов или ошибка| C[Вывод справки]
    B --> |Есть аргументы| D[Цикл мониторинга]
    
    D --> E[CreateToolhelp32Snapshot]
    E --> F[Поиск процесса в снимке]
    
    F --> |Не найден| G[Лог: PROCESS_FIND status=1168]
    G --> H[Завершение работы]
    
    F --> |Найден| I[OpenProcess]
    
    I --> |Отказ в доступе| J[Лог: ACCESS_DENIED status=5]
    J --> K[Пропуск итерации и Sleep]
    
    I --> |Успех| L[GetProcessMemoryInfo]
    L --> M[GetProcessTimes]
    
    M --> N[Вывод PID, памяти, потоков, Uptime]
    N --> O[Sleep interval_ms]
    O --> D
    
    K --> D
```
