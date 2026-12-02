# Лабораторная работа №4. Вариант 16. Ограниченные очереди

## Описание
Моделирование многоступенчатой системы обработки заявок (`Generator -> Stage 1 -> Stage 2 -> Stage 3 -> Collector`). 
Между ступенями реализованы ограниченные FIFO-очереди. При заполнении очереди рабочий поток ожидает освобождения места.

## Требования к среде
- ОС: Windows
- Компилятор: GCC (MinGW) или MSVC
- Python 3.x (для построения графиков)

## Сборка и запуск
1. Перейдите в папку `src`.
2. Скомпилируйте программу:
   ```bash
   gcc main.c -o main.exe -O2
3. Запустите программу:
   ```bash
   ./main.exe 4 или ./main.exe 32


```mermaid
graph LR
    G[Generator] -->|Push| Q1((Queue 1<br>Cap: 4/32))
    Q1 -->|Pop| S1_1[Stage 1.1]
    Q1 -->|Pop| S1_2[Stage 1.2]
    
    S1_1 -->|Push| Q2((Queue 2<br>Cap: 4/32))
    S1_2 -->|Push| Q2
    
    Q2 -->|Pop| S2_1[Stage 2.1]
    Q2 -->|Pop| S2_2[Stage 2.2]
    
    S2_1 -->|Push| Q3((Queue 3<br>Cap: 4/32))
    S2_2 -->|Push| Q3
    
    Q3 -->|Pop| S3_1[Stage 3.1]
    Q3 -->|Pop| S3_2[Stage 3.2]
    
    S3_1 -->|Push| Q4((Queue 4<br>Cap: 4/32))
    S3_2 -->|Push| Q4
    
    Q4 -->|Pop| C[Collector]

    classDef queue fill:#f9f,stroke:#333,stroke-width:2px;
    class Q1,Q2,Q3,Q4 queue;
```
